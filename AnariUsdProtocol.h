#pragma once

// Canonical ANARI-USD / JUSYNC ZMQ wire protocol.


#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

namespace anari_usd_protocol
{

inline constexpr uint32_t ANARI_USD_MAGIC = 0x55534446;             // "USDF"
inline constexpr uint32_t ANARI_USD_PROTOCOL_VERSION = 3;
inline constexpr uint32_t ANARI_USD_MIN_SUPPORTED_PROTOCOL_VERSION = 1;
inline constexpr uint32_t ANARI_USD_DEFAULT_CHUNK_SIZE = 4 * 1024 * 1024;

enum class ZmqMessageType : uint32_t
{
    WORKER_READY = 1,
    WORKER_HEARTBEAT = 2,
    BROKER_ACK = 10,

    REQ_WORKER_STATUS = 20,
    REQ_WORKER_COUNT = 21,
    RESP_WORKER_COUNT = 23,
    REQ_WORKER_LIST = 24,
    RESP_WORKER_STATUS = 22,
    RESP_WORKER_LIST = 25,

    REQ_LIST_FILES = 100,
    REQ_GET_FILE = 101,
    REQ_GET_FRAME = 102,

    RESP_FILE_LIST = 200,
    RESP_FILE_CHUNK = 201,
    RESP_FILE_COMPLETE = 202,
    RESP_NO_FILE = 203,
    RESP_ERROR = 204,

    NOTIFY_FILE_UPDATE = 300,
    NOTIFY_COMMIT_COMPLETE = 301,
    NOTIFY_FILE_UPDATE_V2 = 302,
    NOTIFY_SCENE_UPDATE = 303,
    NOTIFY_PROPERTY_UPDATE = 304,

    REQ_GET_PROPERTY = 400,
    RESP_PROPERTY = 401,

    REQ_SCENE_SNAPSHOT = 500,
    RESP_SCENE_SNAPSHOT = 501,

    AUTH_INIT = 600,
    AUTH_CHALLENGE = 601,
    AUTH_RESPONSE = 602,
    AUTH_RESULT = 603
};

enum class ZmqSceneChangeType : int32_t
{
    None = 0,
    Created = 1,
    Removed = 2,
    Visibility = 3,
    Transform = 4,
    Material = 5,
    Attribute = 6,
    Commit = 7,
    Property = 8
};

enum class ZmqPropertyValuetype : int32_t
{
    None = 0,
    Int = 1,
    Bool = 2,
    Float = 3,
    Float2 = 4,
    Float3 = 5,
    Float4 = 6,
    String = 7,
    Path = 8,
    ArrayRef = 9
};

#pragma pack(push, 1)

struct ZmqFileRequest
{
    uint32_t magic;
    uint32_t message_type;
    uint32_t request_id;
    int32_t target_rank;
    char filename[256];
    uint32_t chunk_size;

    ZmqFileRequest()
    {
        memset(this, 0, sizeof(ZmqFileRequest));
        magic = ANARI_USD_MAGIC;
    }

    void setFilename(const std::string& fname)
    {
        memset(filename, 0, sizeof(filename));
        const size_t copyLen = std::min(fname.size(), sizeof(filename) - 1);
        memcpy(filename, fname.c_str(), copyLen);
    }

    std::string getFilename() const
    {
        return std::string(filename, strnlen(filename, sizeof(filename)));
    }
};

struct ZmqFileChunk
{
    uint32_t magic;
    uint32_t message_type;
    uint32_t request_id;
    int32_t source_rank;
    char filename[256];
    uint64_t file_size;
    uint64_t chunk_offset;
    uint32_t chunk_size;

    ZmqFileChunk()
    {
        memset(this, 0, sizeof(ZmqFileChunk));
        magic = ANARI_USD_MAGIC;
        message_type = static_cast<uint32_t>(ZmqMessageType::RESP_FILE_CHUNK);
    }

    void setFilename(const std::string& fname)
    {
        memset(filename, 0, sizeof(filename));
        const size_t copyLen = std::min(fname.size(), sizeof(filename) - 1);
        memcpy(filename, fname.c_str(), copyLen);
    }

    std::string getFilename() const
    {
        return std::string(filename, strnlen(filename, sizeof(filename)));
    }
};

struct ZmqFileListResponse
{
    uint32_t magic;
    uint32_t message_type;
    uint32_t request_id;
    int32_t source_rank;
    uint32_t file_count;
};

struct ZmqFileComplete
{
    uint32_t magic;
    uint32_t message_type;
    uint32_t request_id;
    int32_t source_rank;
    char filename[256];
    uint64_t total_size;

    ZmqFileComplete()
    {
        memset(this, 0, sizeof(ZmqFileComplete));
        magic = ANARI_USD_MAGIC;
        message_type = static_cast<uint32_t>(ZmqMessageType::RESP_FILE_COMPLETE);
    }

    void setFilename(const std::string& fname)
    {
        memset(filename, 0, sizeof(filename));
        const size_t copyLen = std::min(fname.size(), sizeof(filename) - 1);
        memcpy(filename, fname.c_str(), copyLen);
    }

    std::string getFilename() const
    {
        return std::string(filename, strnlen(filename, sizeof(filename)));
    }
};

struct ZmqWorkerStatusRequest
{
    uint32_t magic;
    uint32_t message_type;
    uint32_t request_id;
    int32_t target_rank;

    ZmqWorkerStatusRequest()
    {
        memset(this, 0, sizeof(ZmqWorkerStatusRequest));
        magic = ANARI_USD_MAGIC;
    }
};

struct ZmqWorkerStatusResponse
{
    uint32_t magic;
    uint32_t message_type;
    uint32_t request_id;
    int32_t source_rank;
    uint32_t worker_count;
    uint32_t worker_status;
    uint64_t last_heartbeat;
    char hostname[64];
    char gpu_info[128];

    ZmqWorkerStatusResponse()
    {
        memset(this, 0, sizeof(ZmqWorkerStatusResponse));
        magic = ANARI_USD_MAGIC;
    }

    void setHostname(const std::string& host)
    {
        memset(hostname, 0, sizeof(hostname));
        const size_t copyLen = std::min(host.size(), sizeof(hostname) - 1);
        memcpy(hostname, host.c_str(), copyLen);
    }

    void setGpuInfo(const std::string& gpu)
    {
        memset(gpu_info, 0, sizeof(gpu_info));
        const size_t copyLen = std::min(gpu.size(), sizeof(gpu_info) - 1);
        memcpy(gpu_info, gpu.c_str(), copyLen);
    }

    std::string getHostname() const
    {
        return std::string(hostname, strnlen(hostname, sizeof(hostname)));
    }

    std::string getGpuInfo() const
    {
        return std::string(gpu_info, strnlen(gpu_info, sizeof(gpu_info)));
    }
};

struct ZmqWorkerListResponse
{
    uint32_t magic;
    uint32_t message_type;
    uint32_t request_id;
    int32_t source_rank;
    uint32_t worker_count;

    ZmqWorkerListResponse()
    {
        memset(this, 0, sizeof(ZmqWorkerListResponse));
        magic = ANARI_USD_MAGIC;
        message_type = static_cast<uint32_t>(ZmqMessageType::RESP_WORKER_LIST);
    }
};

struct ZmqWorkerInfo
{
    int32_t rank;
    char hostname[64];
    char ip_address[64];

    ZmqWorkerInfo()
    {
        memset(this, 0, sizeof(ZmqWorkerInfo));
    }

    void setHostname(const std::string& host)
    {
        memset(hostname, 0, sizeof(hostname));
        const size_t copyLen = std::min(host.size(), sizeof(hostname) - 1);
        memcpy(hostname, host.c_str(), copyLen);
    }

    void setIpAddress(const std::string& ip)
    {
        memset(ip_address, 0, sizeof(ip_address));
        const size_t copyLen = std::min(ip.size(), sizeof(ip_address) - 1);
        memcpy(ip_address, ip.c_str(), copyLen);
    }

    std::string getHostname() const
    {
        return std::string(hostname, strnlen(hostname, sizeof(hostname)));
    }

    std::string getIpAddress() const
    {
        return std::string(ip_address, strnlen(ip_address, sizeof(ip_address)));
    }
};

struct ZmqErrorResponse
{
    uint32_t magic;
    uint32_t message_type;
    uint32_t request_id;
    int32_t error_code;
    char error_message[256];

    ZmqErrorResponse()
    {
        memset(this, 0, sizeof(ZmqErrorResponse));
        magic = ANARI_USD_MAGIC;
        message_type = static_cast<uint32_t>(ZmqMessageType::RESP_ERROR);
    }

    void setErrorMessage(const std::string& msg)
    {
        memset(error_message, 0, sizeof(error_message));
        const size_t copyLen = std::min(msg.size(), sizeof(error_message) - 1);
        memcpy(error_message, msg.c_str(), copyLen);
    }

    std::string getErrorMessage() const
    {
        return std::string(error_message, strnlen(error_message, sizeof(error_message)));
    }
};

struct ZmqPropertyResponse
{
    uint32_t magic;
    uint32_t message_type;
    uint32_t request_id;
    int32_t property_type;
    int32_t int_value;
    char string_value[256];

    ZmqPropertyResponse()
    {
        memset(this, 0, sizeof(ZmqPropertyResponse));
        magic = ANARI_USD_MAGIC;
        message_type = static_cast<uint32_t>(ZmqMessageType::RESP_PROPERTY);
    }

    void setStringValue(const std::string& str)
    {
        memset(string_value, 0, sizeof(string_value));
        const size_t copyLen = std::min(str.size(), sizeof(string_value) - 1);
        memcpy(string_value, str.c_str(), copyLen);
    }

    std::string getStringValue() const
    {
        return std::string(string_value, strnlen(string_value, sizeof(string_value)));
    }
};

struct ZmqFileNotification
{
    uint32_t magic;
    uint32_t message_type;
    int32_t source_rank;
    char filename[256];
    uint64_t file_size;
    uint64_t timestamp;
    uint64_t hash128[2];
    uint64_t hashPrev128[2];
    bool hasOldData;

    ZmqFileNotification()
    {
        memset(this, 0, sizeof(ZmqFileNotification));
        magic = ANARI_USD_MAGIC;
    }

    std::string getFilename() const
    {
        return std::string(filename, strnlen(filename, sizeof(filename)));
    }
};

// File layout (all little-endian, packed):

inline constexpr uint32_t JUSYNC_RAWGEO_MAGIC   = 0x3147534A; // "JSG1"
inline constexpr uint32_t JUSYNC_RAWGEO_VERSION = 3;

// v3 topology of the payload that follows the header.
inline constexpr uint32_t JUSYNC_RAWGEO_TOPOLOGY_POINTS        = 0; // vertex set
inline constexpr uint32_t JUSYNC_RAWGEO_TOPOLOGY_LINEAR_CURVES = 1; // polylines

struct JusyncRawGeoAttrDesc
{
    char     name[32];            // e.g. "attribute0"
    uint32_t components;          // 1..4 floats per element
    uint32_t pad;                 // keep 40-byte struct
};

// v1 header. Frozen: payloads that carry the whole frame (no refinement
// subsets) are still serialized in exactly this layout with version == 1, so
// clients predating progressive refinement keep working untouched.
struct JusyncRawGeoHeaderV1
{
    uint32_t magic;               // JUSYNC_RAWGEO_MAGIC
    uint32_t version;             // == 1
    char     prim_name[64];       // element name, NUL-padded ("bigCloud")
    uint64_t num_points;
    double   time;                // timestep this payload samples
    uint32_t position_components; // always 3 (float3) in v1
    uint32_t color_components;    // 0 = absent, 3 = rgb, 4 = rgba (float)
    uint32_t num_attributes;      // descs following the header
    uint32_t attr_uniform_count;  // per-attribute element count (== num_points)
    uint64_t payload_bytes;       // total bytes of the three data sections
};

// v2 header (milestone-2 #3, progressive refinement): the v1 layout plus a
// complementary-subset lattice. A frame cut into S subsets carries, in each
// payload, the source points whose index i satisfies (i % S) == subset_index;
// subset 0 is the coarse base streamed first. Merged in lattice order the
// subsets rebuild the frame point-for-point identical to a stride-1 stream.
//
// Frozen. v3 appends its curve fields after `full_num_points`, so this struct
// is a byte-exact prefix of the current header.
struct JusyncRawGeoHeaderV2
{
    uint32_t magic;               // JUSYNC_RAWGEO_MAGIC
    uint32_t version;             // == 2
    char     prim_name[64];       // element name, NUL-padded ("bigCloud")
    uint64_t num_points;          // points in THIS payload (subset or whole)
    double   time;                // timestep this payload samples
    uint32_t position_components; // always 3 (float3)
    uint32_t color_components;    // 0 = absent, 3 = rgb, 4 = rgba (float)
    uint32_t num_attributes;      // descs following the header
    uint32_t attr_uniform_count;  // per-attribute element count (== num_points)
    uint64_t payload_bytes;       // total bytes of the data sections
    // --- v2 fields ---
    uint64_t subset_index;        // k in [0, subset_count)
    uint64_t subset_count;        // S; 1 = whole frame in one payload
    uint64_t full_num_points;     // source count the lattice was cut from
};

// v3 header (streamline curves): v2 plus curve topology. Points keep
// `topology == 0` and v2 semantics; curves set `topology == 1` and replace the
// point lattice with a whole-curve lattice (curve ordinals, not point indices).
struct JusyncRawGeoHeader
{
    uint32_t magic;               // JUSYNC_RAWGEO_MAGIC
    uint32_t version;             // 1 (V1 prefix), 2 (V2 prefix) or 3
    char     prim_name[64];       // element name, NUL-padded ("Streamlines")
    uint64_t num_points;          // points in THIS payload (subset or whole)
    double   time;                // timestep this payload samples
    uint32_t position_components; // always 3 (float3)
    uint32_t color_components;    // 0 = absent, 3 = rgb, 4 = rgba (float)
    uint32_t num_attributes;      // descs following the header
    uint32_t attr_uniform_count;  // per-attribute element count (== num_points)
    uint64_t payload_bytes;       // total bytes of the data sections
    // --- v2 fields ---
    uint64_t subset_index;        // k in [0, subset_count)
    uint64_t subset_count;        // S; 1 = whole frame in one payload
    uint64_t full_num_points;     // source count the lattice was cut from
    // --- v3 fields (present when version == 3) ---
    uint32_t topology;            // JUSYNC_RAWGEO_TOPOLOGY_*
    uint32_t curve_count;         // curves in THIS payload
    uint64_t full_curve_count;    // source curve count (C) the lattice was cut from
    uint32_t width_components;    // 0 = absent, 1 = float width per point
    uint32_t flags;               // must be 0

    // On-disk size of the header for a given version (the attribute
    // descriptor table and data sections follow it).
    static size_t header_bytes(uint32_t ver)
    {
        switch (ver)
        {
        case 1:  return sizeof(JusyncRawGeoHeaderV1);
        case 2:  return sizeof(JusyncRawGeoHeaderV2);
        default: return sizeof(JusyncRawGeoHeader);
        }
    }

    // `data` must point at the start of the header; the attribute descriptors
    // live right after it and their component counts complete the byte math.
    bool valid(const void* data, size_t totalBytes) const
    {
        if (magic != JUSYNC_RAWGEO_MAGIC ||
            (version != 1 && version != 2 && version != JUSYNC_RAWGEO_VERSION))
            return false;
        if (position_components != 3 ||
            (color_components != 0 && color_components != 3 && color_components != 4))
            return false;
        if (attr_uniform_count != num_points)
            return false;
        if (version >= 2 &&
            (subset_count == 0 || subset_index >= subset_count ||
             full_num_points < num_points))
            return false;
        if (version == JUSYNC_RAWGEO_VERSION)
        {
            if (flags != 0 ||
                (topology != JUSYNC_RAWGEO_TOPOLOGY_POINTS &&
                 topology != JUSYNC_RAWGEO_TOPOLOGY_LINEAR_CURVES))
                return false;
            if (width_components > 1)
                return false;
            if (topology == JUSYNC_RAWGEO_TOPOLOGY_POINTS)
            {
                if (curve_count != 0 || full_curve_count != 0 || width_components != 0)
                    return false;
            }
            else
            {
                if (curve_count > full_curve_count)
                    return false;
                // Every linear curve needs at least two nodes.
                if (num_points < static_cast<uint64_t>(curve_count) * 2)
                    return false;
            }
        }

        const size_t hdrBytes = header_bytes(version);
        if (totalBytes < hdrBytes)
            return false;
        const size_t descBytes = static_cast<size_t>(num_attributes) * sizeof(JusyncRawGeoAttrDesc);
        if (num_attributes != 0 &&
            descBytes / sizeof(JusyncRawGeoAttrDesc) != num_attributes)
            return false; // multiplication overflow
        if (totalBytes - hdrBytes < descBytes)
            return false;
        if (data == nullptr && descBytes != 0)
            return false;

        uint64_t attrBytes = 0;
        if (descBytes != 0)
        {
            const JusyncRawGeoAttrDesc* descs =
                reinterpret_cast<const JusyncRawGeoAttrDesc*>(static_cast<const uint8_t*>(data) + hdrBytes);
            for (uint32_t i = 0; i < num_attributes; ++i)
            {
                if (descs[i].components < 1 || descs[i].components > 4)
                    return false;
                attrBytes += static_cast<uint64_t>(num_points) * descs[i].components * sizeof(float);
            }
        }

        const uint64_t posBytes = num_points * 3 * sizeof(float);
        const uint64_t colBytes = num_points * color_components * sizeof(float);
        const uint64_t curvesBytes =
            (version == JUSYNC_RAWGEO_VERSION && topology == JUSYNC_RAWGEO_TOPOLOGY_LINEAR_CURVES)
                ? static_cast<uint64_t>(curve_count) * sizeof(uint32_t) : 0;
        const uint64_t widthBytes =
            (version == JUSYNC_RAWGEO_VERSION)
                ? num_points * width_components * sizeof(float) : 0;
        const uint64_t expected = posBytes + colBytes + attrBytes + curvesBytes + widthBytes;

        return payload_bytes == expected &&
               totalBytes - hdrBytes - descBytes >= payload_bytes;
    }
};

// Each version must be a byte-exact prefix of the next, so a lower-version
// buffer can be read into the current struct after zero-initializing it.
static_assert(sizeof(JusyncRawGeoHeaderV1) == 112, "v1 wire size");
static_assert(sizeof(JusyncRawGeoHeaderV2) == 136, "v2 wire size");
static_assert(sizeof(JusyncRawGeoHeader) == 160, "v3 wire size");
static_assert(offsetof(JusyncRawGeoHeaderV2, subset_index) == sizeof(JusyncRawGeoHeaderV1),
    "v2 header must be the v1 layout plus appended fields");
static_assert(offsetof(JusyncRawGeoHeader, topology) == sizeof(JusyncRawGeoHeaderV2),
    "v3 header must be the v2 layout plus appended fields");

struct ZmqWorkerReady
{
    uint32_t magic;
    uint32_t message_type;
    int32_t rank;
    char hostname[64];
    char ip_address[64];

    ZmqWorkerReady()
    {
        memset(this, 0, sizeof(ZmqWorkerReady));
        magic = ANARI_USD_MAGIC;
        message_type = static_cast<uint32_t>(ZmqMessageType::WORKER_READY);
    }

    void setHostname(const std::string& host)
    {
        memset(hostname, 0, sizeof(hostname));
        const size_t copyLen = std::min(host.size(), sizeof(hostname) - 1);
        memcpy(hostname, host.c_str(), copyLen);
    }

    void setIpAddress(const std::string& ip)
    {
        memset(ip_address, 0, sizeof(ip_address));
        const size_t copyLen = std::min(ip.size(), sizeof(ip_address) - 1);
        memcpy(ip_address, ip.c_str(), copyLen);
    }
};

struct ZmqBrokerAck
{
    uint32_t magic;
    uint32_t message_type;
    int32_t broker_rank;
    char broker_address[64];

    ZmqBrokerAck()
    {
        memset(this, 0, sizeof(ZmqBrokerAck));
        magic = ANARI_USD_MAGIC;
        message_type = static_cast<uint32_t>(ZmqMessageType::BROKER_ACK);
    }

    void setBrokerAddress(const std::string& addr)
    {
        memset(broker_address, 0, sizeof(broker_address));
        const size_t copyLen = std::min(addr.size(), sizeof(broker_address) - 1);
        memcpy(broker_address, addr.c_str(), copyLen);
    }
};

struct ZmqSceneUpdate
{
    uint32_t magic;
    uint32_t message_type;
    int32_t source_rank;
    uint64_t timestamp;
    uint64_t commit_id;
    uint64_t revision;
    char prim_path[256];
    char property_name[64];
    int32_t change_type;     // ZmqSceneChangeType
    int32_t value_type;      // ZmqPropertyValuetype
    int64_t int_value;
    float float_value;
    float vec4[4];
    char string_value[128];
    uint32_t payload_size;   // Reserved for future inline payloads / array refs.
    uint32_t reserved;

    ZmqSceneUpdate()
    {
        memset(this, 0, sizeof(ZmqSceneUpdate));
        magic = ANARI_USD_MAGIC;
        message_type = static_cast<uint32_t>(ZmqMessageType::NOTIFY_SCENE_UPDATE);
    }

    void setPrimPath(const std::string& path)
    {
        memset(prim_path, 0, sizeof(prim_path));
        const size_t copyLen = std::min(path.size(), sizeof(prim_path) - 1);
        memcpy(prim_path, path.c_str(), copyLen);
    }

    void setPropertyName(const std::string& name)
    {
        memset(property_name, 0, sizeof(property_name));
        const size_t copyLen = std::min(name.size(), sizeof(property_name) - 1);
        memcpy(property_name, name.c_str(), copyLen);
    }

    void setStringValue(const std::string& value)
    {
        memset(string_value, 0, sizeof(string_value));
        const size_t copyLen = std::min(value.size(), sizeof(string_value) - 1);
        memcpy(string_value, value.c_str(), copyLen);
    }

    std::string getPrimPath() const
    {
        return std::string(prim_path, strnlen(prim_path, sizeof(prim_path)));
    }

    std::string getPropertyName() const
    {
        return std::string(property_name, strnlen(property_name, sizeof(property_name)));
    }

    std::string getStringValue() const
    {
        return std::string(string_value, strnlen(string_value, sizeof(string_value)));
    }
};

// Password handshake (client -> broker -> client -> broker -> client).
// The password itself never crosses the wire: the client proves knowledge
// with HMAC-SHA256(password, nonce) over a broker-generated challenge.

struct ZmqAuthInit
{
    uint32_t magic;
    uint32_t message_type;
    uint32_t protocol_version;
    char session_id[64];
    char username[64];

    ZmqAuthInit()
    {
        memset(this, 0, sizeof(ZmqAuthInit));
        magic = ANARI_USD_MAGIC;
        message_type = static_cast<uint32_t>(ZmqMessageType::AUTH_INIT);
        protocol_version = ANARI_USD_PROTOCOL_VERSION;
    }

    void setSessionId(const std::string& id)
    {
        memset(session_id, 0, sizeof(session_id));
        const size_t copyLen = std::min(id.size(), sizeof(session_id) - 1);
        memcpy(session_id, id.c_str(), copyLen);
    }

    std::string getSessionId() const
    {
        return std::string(session_id, strnlen(session_id, sizeof(session_id)));
    }

    void setUsername(const std::string& name)
    {
        memset(username, 0, sizeof(username));
        const size_t copyLen = std::min(name.size(), sizeof(username) - 1);
        memcpy(username, name.c_str(), copyLen);
    }

    std::string getUsername() const
    {
        return std::string(username, strnlen(username, sizeof(username)));
    }
};

struct ZmqAuthChallenge
{
    uint32_t magic;
    uint32_t message_type;
    uint8_t nonce[32];

    ZmqAuthChallenge()
    {
        memset(this, 0, sizeof(ZmqAuthChallenge));
        magic = ANARI_USD_MAGIC;
        message_type = static_cast<uint32_t>(ZmqMessageType::AUTH_CHALLENGE);
    }
};

struct ZmqAuthResponse
{
    uint32_t magic;
    uint32_t message_type;
    uint8_t digest[32];

    ZmqAuthResponse()
    {
        memset(this, 0, sizeof(ZmqAuthResponse));
        magic = ANARI_USD_MAGIC;
        message_type = static_cast<uint32_t>(ZmqMessageType::AUTH_RESPONSE);
    }
};

struct ZmqAuthResult
{
    uint32_t magic;
    uint32_t message_type;
    int32_t status;          // 0 = accepted, 1 = denied
    char reason[128];

    ZmqAuthResult()
    {
        memset(this, 0, sizeof(ZmqAuthResult));
        magic = ANARI_USD_MAGIC;
        message_type = static_cast<uint32_t>(ZmqMessageType::AUTH_RESULT);
    }

    void setReason(const std::string& r)
    {
        memset(reason, 0, sizeof(reason));
        const size_t copyLen = std::min(r.size(), sizeof(reason) - 1);
        memcpy(reason, r.c_str(), copyLen);
    }

    std::string getReason() const
    {
        return std::string(reason, strnlen(reason, sizeof(reason)));
    }
};

#pragma pack(pop)

namespace MessageUtils
{
    inline bool isValidMagic(uint32_t magic)
    {
        return magic == ANARI_USD_MAGIC;
    }

    inline bool isValidMessageType(uint32_t type)
    {
        switch (static_cast<ZmqMessageType>(type))
        {
            case ZmqMessageType::WORKER_READY:
            case ZmqMessageType::WORKER_HEARTBEAT:
            case ZmqMessageType::BROKER_ACK:
            case ZmqMessageType::REQ_WORKER_STATUS:
            case ZmqMessageType::REQ_WORKER_COUNT:
            case ZmqMessageType::RESP_WORKER_COUNT:
            case ZmqMessageType::REQ_WORKER_LIST:
            case ZmqMessageType::RESP_WORKER_STATUS:
            case ZmqMessageType::RESP_WORKER_LIST:
            case ZmqMessageType::REQ_LIST_FILES:
            case ZmqMessageType::REQ_GET_FILE:
            case ZmqMessageType::REQ_GET_FRAME:
            case ZmqMessageType::RESP_FILE_LIST:
            case ZmqMessageType::RESP_FILE_CHUNK:
            case ZmqMessageType::RESP_FILE_COMPLETE:
            case ZmqMessageType::RESP_NO_FILE:
            case ZmqMessageType::RESP_ERROR:
            case ZmqMessageType::NOTIFY_FILE_UPDATE:
            case ZmqMessageType::NOTIFY_COMMIT_COMPLETE:
            case ZmqMessageType::NOTIFY_FILE_UPDATE_V2:
            case ZmqMessageType::NOTIFY_SCENE_UPDATE:
            case ZmqMessageType::NOTIFY_PROPERTY_UPDATE:
            case ZmqMessageType::REQ_GET_PROPERTY:
            case ZmqMessageType::RESP_PROPERTY:
            case ZmqMessageType::REQ_SCENE_SNAPSHOT:
            case ZmqMessageType::RESP_SCENE_SNAPSHOT:
            case ZmqMessageType::AUTH_INIT:
            case ZmqMessageType::AUTH_CHALLENGE:
            case ZmqMessageType::AUTH_RESPONSE:
            case ZmqMessageType::AUTH_RESULT:
                return true;
            default:
                return false;
        }
    }

    inline bool isNotificationType(uint32_t type)
    {
        return type == static_cast<uint32_t>(ZmqMessageType::NOTIFY_FILE_UPDATE) ||
               type == static_cast<uint32_t>(ZmqMessageType::NOTIFY_COMMIT_COMPLETE) ||
               type == static_cast<uint32_t>(ZmqMessageType::NOTIFY_FILE_UPDATE_V2) ||
               type == static_cast<uint32_t>(ZmqMessageType::NOTIFY_SCENE_UPDATE) ||
               type == static_cast<uint32_t>(ZmqMessageType::NOTIFY_PROPERTY_UPDATE);
    }

    inline bool isSceneUpdateType(uint32_t type)
    {
        return type == static_cast<uint32_t>(ZmqMessageType::NOTIFY_SCENE_UPDATE) ||
               type == static_cast<uint32_t>(ZmqMessageType::NOTIFY_PROPERTY_UPDATE);
    }

    inline const char* getMessageTypeName(uint32_t type)
    {
        switch (static_cast<ZmqMessageType>(type))
        {
            case ZmqMessageType::WORKER_READY: return "WORKER_READY";
            case ZmqMessageType::WORKER_HEARTBEAT: return "WORKER_HEARTBEAT";
            case ZmqMessageType::BROKER_ACK: return "BROKER_ACK";
            case ZmqMessageType::REQ_WORKER_STATUS: return "REQ_WORKER_STATUS";
            case ZmqMessageType::REQ_WORKER_COUNT: return "REQ_WORKER_COUNT";
            case ZmqMessageType::RESP_WORKER_COUNT: return "RESP_WORKER_COUNT";
            case ZmqMessageType::REQ_WORKER_LIST: return "REQ_WORKER_LIST";
            case ZmqMessageType::RESP_WORKER_STATUS: return "RESP_WORKER_STATUS";
            case ZmqMessageType::RESP_WORKER_LIST: return "RESP_WORKER_LIST";
            case ZmqMessageType::REQ_LIST_FILES: return "REQ_LIST_FILES";
            case ZmqMessageType::REQ_GET_FILE: return "REQ_GET_FILE";
            case ZmqMessageType::REQ_GET_FRAME: return "REQ_GET_FRAME";
            case ZmqMessageType::RESP_FILE_LIST: return "RESP_FILE_LIST";
            case ZmqMessageType::RESP_FILE_CHUNK: return "RESP_FILE_CHUNK";
            case ZmqMessageType::RESP_FILE_COMPLETE: return "RESP_FILE_COMPLETE";
            case ZmqMessageType::RESP_NO_FILE: return "RESP_NO_FILE";
            case ZmqMessageType::RESP_ERROR: return "RESP_ERROR";
            case ZmqMessageType::NOTIFY_FILE_UPDATE: return "NOTIFY_FILE_UPDATE";
            case ZmqMessageType::NOTIFY_COMMIT_COMPLETE: return "NOTIFY_COMMIT_COMPLETE";
            case ZmqMessageType::NOTIFY_FILE_UPDATE_V2: return "NOTIFY_FILE_UPDATE_V2";
            case ZmqMessageType::NOTIFY_SCENE_UPDATE: return "NOTIFY_SCENE_UPDATE";
            case ZmqMessageType::NOTIFY_PROPERTY_UPDATE: return "NOTIFY_PROPERTY_UPDATE";
            case ZmqMessageType::REQ_GET_PROPERTY: return "REQ_GET_PROPERTY";
            case ZmqMessageType::RESP_PROPERTY: return "RESP_PROPERTY";
            case ZmqMessageType::REQ_SCENE_SNAPSHOT: return "REQ_SCENE_SNAPSHOT";
            case ZmqMessageType::RESP_SCENE_SNAPSHOT: return "RESP_SCENE_SNAPSHOT";
            case ZmqMessageType::AUTH_INIT: return "AUTH_INIT";
            case ZmqMessageType::AUTH_CHALLENGE: return "AUTH_CHALLENGE";
            case ZmqMessageType::AUTH_RESPONSE: return "AUTH_RESPONSE";
            case ZmqMessageType::AUTH_RESULT: return "AUTH_RESULT";
            default: return "UNKNOWN";
        }
    }
}

static_assert(sizeof(ZmqFileRequest) == 276, "ZmqFileRequest wire layout changed");
static_assert(sizeof(ZmqFileChunk) == 292, "ZmqFileChunk wire layout changed");
static_assert(sizeof(ZmqFileListResponse) == 20, "ZmqFileListResponse wire layout changed");
static_assert(sizeof(ZmqFileComplete) == 280, "ZmqFileComplete wire layout changed");
static_assert(sizeof(ZmqWorkerStatusRequest) == 16, "ZmqWorkerStatusRequest wire layout changed");
static_assert(sizeof(ZmqWorkerStatusResponse) == 224, "ZmqWorkerStatusResponse wire layout changed");
static_assert(sizeof(ZmqWorkerListResponse) == 20, "ZmqWorkerListResponse wire layout changed");
static_assert(sizeof(ZmqWorkerInfo) == 132, "ZmqWorkerInfo wire layout changed");
static_assert(sizeof(ZmqErrorResponse) == 272, "ZmqErrorResponse wire layout changed");
static_assert(sizeof(ZmqPropertyResponse) == 276, "ZmqPropertyResponse wire layout changed");
static_assert(sizeof(ZmqFileNotification) == 317, "ZmqFileNotification wire layout changed");
static_assert(sizeof(ZmqWorkerReady) == 140, "ZmqWorkerReady wire layout changed");
static_assert(sizeof(ZmqBrokerAck) == 76, "ZmqBrokerAck wire layout changed");
static_assert(sizeof(ZmqSceneUpdate) == 528, "ZmqSceneUpdate wire layout changed");
static_assert(sizeof(ZmqAuthInit) == 140, "ZmqAuthInit wire layout changed");
static_assert(sizeof(ZmqAuthChallenge) == 40, "ZmqAuthChallenge wire layout changed");
static_assert(sizeof(ZmqAuthResponse) == 40, "ZmqAuthResponse wire layout changed");
static_assert(sizeof(ZmqAuthResult) == 140, "ZmqAuthResult wire layout changed");

} // namespace anari_usd_protocol
