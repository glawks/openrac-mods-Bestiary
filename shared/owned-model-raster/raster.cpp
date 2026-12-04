// SPDX-License-Identifier: GPL-3.0-or-later
#include "raster.hpp"
#include "common/json.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <fstream>
#include <limits>
#include <stdexcept>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <shellapi.h>
#include <wincodec.h>
#include <wrl/client.h>
#endif

namespace owned_model_raster {
namespace fs = std::filesystem;
using Bytes = Pixels;

fs::path utf8_path(std::string_view text) {
    return fs::path(std::u8string(text.begin(), text.end()));
}

namespace {
using openrac::json::Value;

struct Vec3 {
    float x, y, z;
};
Vec3 operator*(Vec3 a, float b) { return {a.x * b, a.y * b, a.z * b}; }
Vec3 operator+(Vec3 a, Vec3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
float dot(Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
float length(Vec3 a) { return std::sqrt(dot(a, a)); }
std::uint64_t hash(const unsigned char* bytes, std::size_t count,
                   std::uint64_t n = 14695981039346656037ull) {
    for (std::size_t i = 0; i < count; ++i) {
        n ^= bytes[i];
        n *= 1099511628211ull;
    }
    return n;
}
Bytes read_file(const fs::path& path, std::size_t maximum = 64 * 1024 * 1024) {
    std::ifstream stream(path, std::ios::binary | std::ios::ate);
    if (!stream)
        throw std::runtime_error("Cannot read GLB asset: " + path.filename().string());
    const auto length = stream.tellg();
    if (length < 0 || std::uint64_t(length) > maximum)
        throw std::runtime_error("GLB asset exceeds safe size");
    Bytes bytes(static_cast<std::size_t>(length));
    stream.seekg(0);
    if (!bytes.empty() &&
        !stream.read(reinterpret_cast<char*>(bytes.data()), std::streamsize(bytes.size())))
        throw std::runtime_error("Truncated GLB asset");
    return bytes;
}
std::uint32_t u32(const unsigned char* at) {
    std::uint32_t n;
    std::memcpy(&n, at, 4);
    return n;
}
std::size_t integer(const Value& value, std::size_t fallback = 0) {
    if (!value.is_number())
        return fallback;
    const auto n = value.number();
    if (!std::isfinite(n) || n < 0 || n > 16777216 || std::floor(n) != n)
        throw std::runtime_error("Invalid GLB integer");
    return std::size_t(n);
}
struct Glb {
    Value json;
    Bytes bin, raw;
    fs::path path;
};
Glb load_glb(const fs::path& path) {
    Glb glb;
    glb.path = path;
    glb.raw = read_file(path);
    if (glb.raw.size() < 20 || u32(glb.raw.data()) != 0x46546c67 || u32(glb.raw.data() + 4) != 2 ||
        u32(glb.raw.data() + 8) != glb.raw.size())
        throw std::runtime_error("Invalid GLB header");
    bool json = false, bin = false;
    for (std::size_t at = 12; at + 8 <= glb.raw.size();) {
        const auto size = u32(glb.raw.data() + at), kind = u32(glb.raw.data() + at + 4);
        at += 8;
        if (size > glb.raw.size() - at)
            throw std::runtime_error("Invalid GLB chunk");
        if (kind == 0x4e4f534a && !json) {
            std::string error;
            if (!openrac::json::parse({reinterpret_cast<const char*>(glb.raw.data() + at), size},
                                      glb.json, error))
                throw std::runtime_error(error);
            json = true;
        } else if (kind == 0x004e4942 && !bin) {
            glb.bin.assign(glb.raw.begin() + std::ptrdiff_t(at),
                           glb.raw.begin() + std::ptrdiff_t(at + size));
            bin = true;
        }
        at += size;
    }
    if (!json || !bin)
        throw std::runtime_error("GLB needs JSON and embedded BIN");
    return glb;
}
using Rows = std::vector<std::vector<float>>;
Rows accessor(const Glb& glb, std::size_t index) {
    const auto& as = glb.json["accessors"][index];
    if (!as.is_object() || as["sparse"].is_object())
        throw std::runtime_error("Unsupported GLB accessor");
    const auto& view = glb.json["bufferViews"][integer(as["bufferView"])];
    if (!view.is_object() || integer(view["buffer"]) != 0)
        throw std::runtime_error("Invalid GLB buffer view");
    const auto type = as["type"].string();
    const unsigned n = type == "SCALAR" ? 1
                       : type == "VEC2" ? 2
                       : type == "VEC3" ? 3
                       : type == "VEC4" ? 4
                       : type == "MAT4" ? 16
                                        : 0;
    const auto kind = integer(as["componentType"]);
    const unsigned bytes = kind == 5120 || kind == 5121   ? 1
                           : kind == 5122 || kind == 5123 ? 2
                           : kind == 5125 || kind == 5126 ? 4
                                                          : 0;
    if (!n || !bytes)
        throw std::runtime_error("Unsupported GLB accessor type");
    const auto count = integer(as["count"]),
               start = integer(view["byteOffset"]) + integer(as["byteOffset"]),
               stride = integer(view["byteStride"], n * bytes);
    const auto view_start = integer(view["byteOffset"]), view_size = integer(view["byteLength"]);
    if (count > 2000000 || stride < n * bytes || view_start > glb.bin.size() ||
        view_size > glb.bin.size() - view_start || start > view_start + view_size ||
        (count && (count - 1) > ((view_start + view_size - start >= n * bytes)
                                     ? (view_start + view_size - start - n * bytes) / stride
                                     : 0)) ||
        (count && view_start + view_size - start < n * bytes))
        throw std::runtime_error("GLB accessor is out of bounds");
    Rows out(count, std::vector<float>(n));
    const bool normalized = as["normalized"].boolean();
    for (std::size_t i = 0; i < count; ++i)
        for (unsigned j = 0; j < n; ++j) {
            const auto* p = glb.bin.data() + start + i * stride + j * bytes;
            float value{};
            switch (kind) {
            case 5120: {
                std::int8_t x;
                std::memcpy(&x, p, 1);
                value = normalized ? std::max(-1.f, float(x) / 127) : float(x);
                break;
            }
            case 5121:
                value = normalized ? float(*p) / 255 : float(*p);
                break;
            case 5122: {
                std::int16_t x;
                std::memcpy(&x, p, 2);
                value = normalized ? std::max(-1.f, float(x) / 32767) : float(x);
                break;
            }
            case 5123: {
                std::uint16_t x;
                std::memcpy(&x, p, 2);
                value = normalized ? float(x) / 65535 : float(x);
                break;
            }
            case 5125:
                value = float(u32(p));
                break;
            case 5126:
                std::memcpy(&value, p, 4);
                break;
            }
            if (!std::isfinite(value))
                throw std::runtime_error("Nonfinite GLB geometry");
            out[i][j] = value;
        }
    return out;
}

using Matrix = std::array<float, 16>;

Matrix multiply(const Matrix& a, const Matrix& b) {
    Matrix out{};
    for (std::size_t column = 0; column < 4; ++column) {
        for (std::size_t row = 0; row < 4; ++row) {
            for (std::size_t k = 0; k < 4; ++k) {
                out[column * 4 + row] += a[k * 4 + row] * b[column * 4 + k];
            }
        }
    }
    return out;
}

Vec3 apply(const Matrix& m, Vec3 v, float w) {
    return {
        m[0] * v.x + m[4] * v.y + m[8] * v.z + m[12] * w,
        m[1] * v.x + m[5] * v.y + m[9] * v.z + m[13] * w,
        m[2] * v.x + m[6] * v.y + m[10] * v.z + m[14] * w,
    };
}

using Transform = std::array<float, 4>;

struct JointTransform {
    Transform position{0, 0, 0, 0};
    Transform rotation{0, 0, 0, 1};
    Transform scale{1, 1, 1, 0};
};

Transform transform(const Value& value, Transform fallback, std::size_t components) {
    if (value.items().size() == components) {
        for (std::size_t index = 0; index < components; ++index) {
            fallback[index] = static_cast<float>(value[index].number());
        }
    }
    return fallback;
}

Matrix to_matrix(const JointTransform& transform) {
    const auto [x, y, z, w] = transform.rotation;
    const auto [sx, sy, sz, unused_scale] = transform.scale;
    const auto [tx, ty, tz, unused_position] = transform.position;
    return {
        (1 - 2 * (y * y + z * z)) * sx,
        2 * (x * y + z * w) * sx,
        2 * (x * z - y * w) * sx,
        0,
        2 * (x * y - z * w) * sy,
        (1 - 2 * (x * x + z * z)) * sy,
        2 * (y * z + x * w) * sy,
        0,
        2 * (x * z + y * w) * sz,
        2 * (y * z - x * w) * sz,
        (1 - 2 * (x * x + y * y)) * sz,
        0,
        tx,
        ty,
        tz,
        1,
    };
}

void sample_channel(Transform& out, const Rows& times, const Rows& values, std::size_t components,
                    float phase, bool interpolate, bool rotation) {
    if (times.empty() || values.size() != times.size() || times.front().size() != 1) {
        return;
    }
    const float when = std::lerp(times.front()[0], times.back()[0], phase);
    const auto after = std::upper_bound(times.begin(), times.end(), when,
                                        [](float key, const auto& row) { return key < row[0]; });
    const auto a = static_cast<std::size_t>(std::max<std::ptrdiff_t>(after - times.begin() - 1, 0));
    const auto b = std::min(a + 1, times.size() - 1);
    if (values[a].size() != components || values[b].size() != components) {
        return;
    }
    const float span = times[b][0] - times[a][0];
    const float f = span > 0 && interpolate ? (when - times[a][0]) / span : 0;
    float sign = 1;
    if (rotation) {
        float dot_product = 0;
        for (std::size_t i = 0; i < components; ++i) {
            dot_product += values[a][i] * values[b][i];
        }
        sign = dot_product < 0.f ? -1.f : 1.f;
    }
    float norm = 0;
    for (std::size_t i = 0; i < components; ++i) {
        out[i] = std::lerp(values[a][i], sign * values[b][i], f);
        norm += out[i] * out[i];
    }
    if (rotation && norm > 0) {
        for (float& v : out) {
            v /= std::sqrt(norm);
        }
    }
}

std::vector<Matrix> skin_matrices(const Glb& glb, std::size_t mesh, Pose pose) {
    const auto& animation = glb.json["animations"][static_cast<std::size_t>(pose.sequence)];
    const auto& nodes = glb.json["nodes"].items();
    if (!animation.is_object() || nodes.empty() || nodes.size() > 512) {
        return {};
    }
    const Value* skin = nullptr;
    for (const auto& node : nodes) {
        if (node["mesh"].is_number() && integer(node["mesh"]) == mesh && node["skin"].is_number()) {
            skin = &glb.json["skins"][integer(node["skin"])];
            break;
        }
    }
    if (skin == nullptr || !skin->is_object()) {
        return {};
    }
    const auto& joints = (*skin)["joints"].items();
    const auto inverses = accessor(glb, integer((*skin)["inverseBindMatrices"]));
    if (inverses.size() != joints.size() || joints.empty()) {
        return {};
    }

    std::vector<JointTransform> transforms(nodes.size());
    std::vector<std::size_t> parents(nodes.size(), nodes.size());
    for (std::size_t i = 0; i < nodes.size(); ++i) {
        const auto& node = nodes[i];
        // The extracted RAC1 skeletons express joint transforms as TRS.
        if (node["matrix"].is_array()) {
            return {};
        }
        auto& x = transforms[i];
        x.position = transform(node["translation"], x.position, 3);
        x.rotation = transform(node["rotation"], x.rotation, 4);
        x.scale = transform(node["scale"], x.scale, 3);
        for (const auto& child : node["children"].items()) {
            const auto index = integer(child);
            if (index >= nodes.size() || parents[index] != nodes.size()) {
                return {};
            }
            parents[index] = i;
        }
    }

    for (const auto& channel : animation["channels"].items()) {
        const auto& target = channel["target"];
        const auto index = integer(target["node"]);
        const auto path = target["path"].string();
        if (index >= nodes.size() ||
            (path != "translation" && path != "rotation" && path != "scale")) {
            continue;
        }
        const auto& sampler = animation["samplers"][integer(channel["sampler"])];
        const auto interpolation = sampler["interpolation"].string();
        if (interpolation != "LINEAR" && interpolation != "STEP" && !interpolation.empty()) {
            continue;
        }
        const auto times = accessor(glb, integer(sampler["input"]));
        const auto values = accessor(glb, integer(sampler["output"]));
        auto& x = transforms[index];
        const bool rotation = path == "rotation";
        sample_channel(rotation ? x.rotation : (path == "translation" ? x.position : x.scale),
                       times, values, rotation ? 4 : 3, pose.phase, interpolation != "STEP",
                       rotation);
    }

    std::vector<Matrix> local;
    local.reserve(transforms.size());
    for (const auto& x : transforms) {
        local.push_back(to_matrix(x));
    }
    std::vector<Matrix> result;
    result.reserve(joints.size());
    for (std::size_t i = 0; i < joints.size(); ++i) {
        const auto joint = integer(joints[i]);
        if (joint >= nodes.size() || inverses[i].size() != 16) {
            return {};
        }
        Matrix world = local[joint];
        std::size_t above = parents[joint];
        for (std::size_t depth = 0; above < nodes.size(); ++depth) {
            if (depth >= nodes.size()) {
                return {};
            }
            world = multiply(local[above], world);
            above = parents[above];
        }
        Matrix inverse{};
        std::copy(inverses[i].begin(), inverses[i].end(), inverse.begin());
        result.push_back(multiply(world, inverse));
    }
    return result;
}

struct Image {
    unsigned width{}, height{};
    Bytes rgba;
};
#ifdef _WIN32
using Microsoft::WRL::ComPtr;
struct ComScope {
    HRESULT result = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    ~ComScope() {
        if (SUCCEEDED(result))
            CoUninitialize();
    }
};
void checked(HRESULT result, const char* operation) {
    if (FAILED(result))
        throw std::runtime_error(operation);
}
ComPtr<IWICImagingFactory> imaging() {
    ComPtr<IWICImagingFactory> factory;
    checked(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
                             IID_PPV_ARGS(&factory)),
            "Cannot create thumbnail decoder");
    return factory;
}
Image decode_png(const Bytes& bytes) {
    if (bytes.empty() || bytes.size() > 64 * 1024 * 1024)
        throw std::runtime_error("Invalid GLB texture");
    auto factory = imaging();
    ComPtr<IWICStream> stream;
    checked(factory->CreateStream(&stream), "Cannot create texture stream");
    checked(stream->InitializeFromMemory(const_cast<BYTE*>(bytes.data()), DWORD(bytes.size())),
            "Cannot read texture stream");
    ComPtr<IWICBitmapDecoder> decoder;
    checked(factory->CreateDecoderFromStream(stream.Get(), nullptr, WICDecodeMetadataCacheOnLoad,
                                             &decoder),
            "Cannot decode GLB texture");
    ComPtr<IWICBitmapFrameDecode> frame;
    checked(decoder->GetFrame(0, &frame), "Cannot read GLB texture frame");
    Image image;
    checked(frame->GetSize(&image.width, &image.height), "Cannot size GLB texture");
    if (!image.width || !image.height || image.width > 8192 || image.height > 8192)
        throw std::runtime_error("GLB texture dimensions exceed budget");
    image.rgba.resize(std::size_t(image.width) * image.height * 4);
    ComPtr<IWICFormatConverter> convert;
    checked(factory->CreateFormatConverter(&convert), "Cannot create texture converter");
    checked(convert->Initialize(frame.Get(), GUID_WICPixelFormat32bppRGBA, WICBitmapDitherTypeNone,
                                nullptr, 0, WICBitmapPaletteTypeCustom),
            "Cannot convert texture pixels");
    checked(
        convert->CopyPixels(nullptr, image.width * 4, UINT(image.rgba.size()), image.rgba.data()),
        "Cannot copy texture pixels");
    return image;
}
#else
Image decode_png(const Bytes&) {
    throw std::runtime_error("Windows WIC thumbnail decoding required");
}
#endif
struct Vertex {
    Vec3 p{}, normal{0, 0, 1};
    float u{}, v{};
    std::array<float, 4> color{{1, 1, 1, 1}};
};
struct Triangle {
    std::array<Vertex, 3> vertices;
    int image = -1;
    std::array<float, 4> color{{1, 1, 1, 1}};
    float cutoff = .5f;
};
struct Geometry {
    std::vector<Triangle> triangles;
    std::vector<Image> images;
};
std::vector<Bytes> image_sources(const Glb& glb) {
    std::vector<Bytes> result;
    const auto root = glb.path.parent_path().parent_path().lexically_normal();
    for (const auto& source : glb.json["images"].items()) {
        Bytes bytes;
        const auto uri = source["uri"].string();
        if (!uri.empty()) {
            const auto path = (glb.path.parent_path() / utf8_path(uri)).lexically_normal();
            const auto relative = path.lexically_relative(root);
            if (relative.empty() || relative.is_absolute() || *relative.begin() == "..")
                throw std::runtime_error("GLB texture path leaves its level");
            bytes = read_file(path);
        } else {
            const auto& view = glb.json["bufferViews"][integer(source["bufferView"])];
            const auto start = integer(view["byteOffset"]), size = integer(view["byteLength"]);
            if (start > glb.bin.size() || size > glb.bin.size() - start)
                throw std::runtime_error("GLB image buffer out of bounds");
            bytes.assign(glb.bin.begin() + std::ptrdiff_t(start),
                         glb.bin.begin() + std::ptrdiff_t(start + size));
        }
        result.push_back(std::move(bytes));
    }
    return result;
}
void pose_vertex(Vertex& v, const std::vector<Matrix>& skin, const std::vector<float>& joints,
                 const std::vector<float>& weights) {
    if (joints.size() != 4 || weights.size() != 4) {
        return;
    }
    float total_weight = 0;
    Vec3 point{};
    Vec3 normal{};
    for (std::size_t i = 0; i < 4; ++i) {
        if (joints[i] < 0 || joints[i] >= skin.size() || weights[i] <= 0) {
            continue;
        }
        const auto& joint = skin[static_cast<std::size_t>(joints[i])];
        point = point + apply(joint, v.p, 1) * weights[i];
        normal = normal + apply(joint, v.normal, 0) * weights[i];
        total_weight += weights[i];
    }
    if (total_weight > 0) {
        v.p = point * (1 / total_weight);
        v.normal = normal * (1 / total_weight);
    }
}

Geometry geometry(const Glb& glb, const std::vector<Bytes>& textures, Pose pose) {
    Geometry result;
    for (const auto& texture : textures)
        result.images.push_back(decode_png(texture));
    const auto& meshes = glb.json["meshes"].items();
    for (std::size_t m = 0; m < meshes.size(); ++m) {
        const auto& mesh = meshes[m];
        std::vector<Matrix> skin;
        if (pose.sequence >= 0) {
            try {
                skin = skin_matrices(glb, m, pose);
            } catch (const std::runtime_error&) {
                // An unsupported animation may still have usable bind-pose geometry.
            }
        }
        for (const auto& primitive : mesh["primitives"].items()) {
            if (integer(primitive["mode"], 4) != 4)
                continue;
            const auto& attrs = primitive["attributes"];
            const auto positions = accessor(glb, integer(attrs["POSITION"]));
            const auto normals =
                attrs["NORMAL"].is_number() ? accessor(glb, integer(attrs["NORMAL"])) : Rows{};
            const auto uv = attrs["TEXCOORD_0"].is_number()
                                ? accessor(glb, integer(attrs["TEXCOORD_0"]))
                                : Rows{};
            const auto color =
                attrs["COLOR_0"].is_number() ? accessor(glb, integer(attrs["COLOR_0"])) : Rows{};
            const auto joints = !skin.empty() && attrs["JOINTS_0"].is_number()
                                    ? accessor(glb, integer(attrs["JOINTS_0"]))
                                    : Rows{};
            const auto weights = !joints.empty() && attrs["WEIGHTS_0"].is_number()
                                     ? accessor(glb, integer(attrs["WEIGHTS_0"]))
                                     : Rows{};
            Rows indices;
            if (primitive["indices"].is_number())
                indices = accessor(glb, integer(primitive["indices"]));
            else
                for (std::size_t i = 0; i < positions.size(); ++i)
                    indices.push_back({float(i)});
            const auto& material = glb.json["materials"][integer(primitive["material"])];
            int image = -1;
            const auto& texture = material["pbrMetallicRoughness"]["baseColorTexture"]["index"];
            if (texture.is_number()) {
                const auto& source = glb.json["textures"][integer(texture)]["source"];
                if (source.is_number())
                    image = int(integer(source));
            }
            for (std::size_t i = 0; i + 2 < indices.size(); i += 3) {
                Triangle triangle;
                triangle.image = image;
                if (material["alphaCutoff"].is_number())
                    triangle.cutoff = float(material["alphaCutoff"].number());
                const auto& factor = material["pbrMetallicRoughness"]["baseColorFactor"].items();
                if (factor.size() == 4)
                    for (unsigned k = 0; k < 4; ++k)
                        triangle.color[k] = float(factor[k].number(1));
                for (unsigned j = 0; j < 3; ++j) {
                    const auto index = std::size_t(indices[i + j][0]);
                    if (index >= positions.size() || positions[index].size() != 3)
                        throw std::runtime_error("Invalid GLB triangle index");
                    auto& vertex = triangle.vertices[j];
                    const auto& p = positions[index];
                    vertex.p = {p[0], p[1], p[2]};
                    if (index < normals.size() && normals[index].size() >= 3)
                        vertex.normal = {normals[index][0], normals[index][1], normals[index][2]};
                    if (index < uv.size() && uv[index].size() >= 2) {
                        vertex.u = uv[index][0];
                        vertex.v = uv[index][1];
                    }
                    if (index < color.size())
                        for (unsigned k = 0; k < std::min<std::size_t>(4, color[index].size()); ++k)
                            vertex.color[k] = color[index][k];
                    if (index < joints.size() && index < weights.size()) {
                        pose_vertex(vertex, skin, joints[index], weights[index]);
                    }
                }
                result.triangles.push_back(triangle);
            }
        }
    }
    if (result.triangles.empty() || result.triangles.size() > 100000)
        throw std::runtime_error("GLB has no supported geometry or exceeds raster budget");
    return result;
}
Vec3 normalize(Vec3 v) {
    const auto n = length(v);
    return n > 1.e-8f ? v * (1 / n) : Vec3{0, 0, 1};
}
Vec3 cross(Vec3 a, Vec3 b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
Bytes raster(const Geometry& mesh, unsigned Size, Camera camera) {
    const auto view = normalize({camera.direction[0], camera.direction[1], camera.direction[2]}),
               right = normalize(cross({0, 0, 1}, view)), up = cross(view, right),
               light = normalize({-.5f, -.8f, 1});
    float minx = std::numeric_limits<float>::max(), miny = minx, maxx = -minx, maxy = -minx;
    for (const auto& t : mesh.triangles)
        for (const auto& v : t.vertices) {
            const float x = dot(v.p, right), y = dot(v.p, up);
            minx = std::min(minx, x);
            maxx = std::max(maxx, x);
            miny = std::min(miny, y);
            maxy = std::max(maxy, y);
        }
    const float extent = std::max(maxx - minx, maxy - miny);
    if (!std::isfinite(extent) || extent <= 1.e-6f)
        throw std::runtime_error("Degenerate GLB thumbnail");
    const float scale = (float(Size) * 0.890625f) / extent, cx = (minx + maxx) * .5f,
                cy = (miny + maxy) * .5f;
    Bytes rgba(Size * Size * 4);
    std::vector<float> depth(Size * Size, -std::numeric_limits<float>::infinity());
    auto edge = [](float ax, float ay, float bx, float by, float px, float py) {
        return (px - ax) * (by - ay) - (py - ay) * (bx - ax);
    };
    for (const auto& triangle : mesh.triangles) {
        std::array<float, 3> x{}, y{}, z{};
        for (unsigned i = 0; i < 3; ++i) {
            const auto& v = triangle.vertices[i];
            x[i] = (dot(v.p, right) - cx) * scale + Size * .5f;
            y[i] = Size * .5f - (dot(v.p, up) - cy) * scale;
            z[i] = dot(v.p, view);
        }
        const float area = edge(x[0], y[0], x[1], y[1], x[2], y[2]);
        if (std::abs(area) < .00001f)
            continue;
        const int left = std::clamp(int(std::floor(*std::min_element(x.begin(), x.end()))), 0,
                                    int(Size) - 1),
                  top = std::clamp(int(std::floor(*std::min_element(y.begin(), y.end()))), 0,
                                   int(Size) - 1);
        const int endx = std::clamp(int(std::ceil(*std::max_element(x.begin(), x.end()))), 0,
                                    int(Size) - 1),
                  endy = std::clamp(int(std::ceil(*std::max_element(y.begin(), y.end()))), 0,
                                    int(Size) - 1);
        for (int py = top; py <= endy; ++py)
            for (int px = left; px <= endx; ++px) {
                const float a = edge(x[1], y[1], x[2], y[2], px + .5f, py + .5f) / area,
                            b = edge(x[2], y[2], x[0], y[0], px + .5f, py + .5f) / area,
                            c = 1 - a - b;
                if (a < 0 || b < 0 || c < 0)
                    continue;
                const auto index = unsigned(py) * Size + unsigned(px);
                const float distance = a * z[0] + b * z[1] + c * z[2];
                if (distance <= depth[index])
                    continue;
                const auto& v = triangle.vertices;
                std::array<float, 4> color{};
                for (unsigned k = 0; k < 4; ++k)
                    color[k] = (a * v[0].color[k] + b * v[1].color[k] + c * v[2].color[k]) *
                               triangle.color[k];
                if (triangle.image >= 0 && std::size_t(triangle.image) < mesh.images.size()) {
                    const auto& image = mesh.images[std::size_t(triangle.image)];
                    const float u = a * v[0].u + b * v[1].u + c * v[2].u,
                                t = a * v[0].v + b * v[1].v + c * v[2].v;
                    const auto tx = std::min(image.width - 1,
                                             unsigned((u - std::floor(u)) * float(image.width))),
                               ty = std::min(image.height - 1,
                                             unsigned((t - std::floor(t)) * float(image.height)));
                    for (unsigned k = 0; k < 4; ++k)
                        color[k] *= float(image.rgba[(ty * image.width + tx) * 4 + k]) / 255.f;
                }
                if (color[3] < triangle.cutoff)
                    continue;
                const auto normal = normalize(v[0].normal * a + v[1].normal * b + v[2].normal * c);
                const float shade =
                    std::lerp(camera.ambient_light, 1.f, std::max(0.f, dot(normal, light)));
                for (unsigned k = 0; k < 3; ++k)
                    rgba[index * 4 + k] =
                        std::uint8_t(std::clamp(color[k] * shade * 255.f, 0.f, 255.f));
                rgba[index * 4 + 3] = 255;
                depth[index] = distance;
            }
    }
    return rgba;
}
} // namespace

std::uint64_t content_hash(std::span<const std::uint8_t> bytes) {
    return hash(bytes.data(), bytes.size());
}

struct Model::Data {
    Glb glb;
    std::vector<Bytes> textures;
    std::uint64_t key;
};

Model::Model(const fs::path& path, std::string_view format_version)
    : data_(std::make_unique<Data>()) {
    data_->glb = load_glb(path);
    data_->textures = image_sources(data_->glb);
    auto key =
        hash(reinterpret_cast<const unsigned char*>(format_version.data()), format_version.size());
    key = hash(data_->glb.raw.data(), data_->glb.raw.size(), key);
    for (const Bytes& texture : data_->textures) {
        key = hash(texture.data(), texture.size(), key);
    }
    data_->key = key;
}

Model::~Model() = default;

std::uint64_t Model::fingerprint() const noexcept { return data_->key; }

Pixels Model::render(unsigned side, Camera camera, Pose pose) const {
    if (side < 32 || side > 512) {
        throw std::invalid_argument("Invalid owned model raster dimensions");
    }
#ifdef _WIN32
    ComScope com;
#endif
    return raster(geometry(data_->glb, data_->textures, pose), side, camera);
}

fs::path levels_for_process(std::string_view version) {
#ifdef _WIN32
    int argc{};
    auto argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    std::vector<fs::path> arguments;
    if (argv) {
        try {
            for (int i = 1; i < argc; ++i)
                arguments.emplace_back(argv[i]);
        } catch (...) {
            LocalFree(argv);
            throw;
        }
        LocalFree(argv);
    }
    fs::path data;
    const DWORD size = GetEnvironmentVariableW(L"OPENRAC_DATA", nullptr, 0);
    if (size) {
        std::vector<wchar_t> buffer(size);
        const DWORD count = GetEnvironmentVariableW(L"OPENRAC_DATA", buffer.data(), size);
        if (count && count < size)
            data = std::wstring(buffer.data(), count);
    }
    return levels_from_arguments(arguments, version, data);
#else
    (void)version;
    return {};
#endif
}
fs::path levels_from_arguments(std::span<const fs::path> arguments, std::string_view version,
                               const fs::path& environment_data) {
    fs::path levels, data;
    for (std::size_t i = 0; i < arguments.size(); ++i) {
        if (arguments[i] == "--levels" && i + 1 < arguments.size())
            levels = arguments[++i];
        else if (arguments[i] == "--data" && i + 1 < arguments.size())
            data = arguments[++i];
    }
    if (levels.empty()) {
        if (data.empty())
            data = environment_data;
        if (data.empty() || (version != "pal" && version != "ntsc"))
            return {};
        levels = data / "port" / version;
    }
    // options.cpp::levels_or_flat: PAL exports predating the per-version layout
    // remain in the parent until the player extracts them again.
    std::error_code ec;
    const auto flat = levels.parent_path();
    if (version == "pal" && levels.filename() == "pal" &&
        !fs::exists(levels / "level_99" / "manifest.json", ec) &&
        fs::exists(flat / "level_99" / "manifest.json", ec))
        return flat;
    return levels;
}
} // namespace owned_model_raster
