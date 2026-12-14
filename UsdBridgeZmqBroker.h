#ifndef USD_BRIDGE_ZMQ_BROKER_H
#define USD_BRIDGE_ZMQ_BROKER_H

#include <memory>
#include <string>
#include <vector>
#include <map>
#include <set>
#include <array>
#include <cstdint>
#include <chrono>
#include <mutex>
#include <thread>
#include <atomic>
#include <zmq.hpp>

#include "AnariUsdProtocol.h"
#include "UsdBridge/UsdBridgeMemoryStore.h"

namespace usd_bridge {

// Compatibility aliases for the canonical protocol header.

using anari_usd_protocol::ZmqMessageType;
using anari_usd_protocol::ZmqSceneChangeType;
using anari_usd_protocol::ZmqPropertyValuetype;
using anari_usd_protocol::ZmqFileRequest;
using anari_usd_protocol::ZmqFileChunk;
using anari_usd_protocol::ZmqFileComplete;
using anari_usd_protocol::ZmqFileNotification;
using anari_usd_protocol::ZmqPropertyResponse;
using anari_usd_protocol::ZmqSceneUpdate;
using anari_usd_protocol::ZmqAuthInit;
using anari_usd_protocol::ZmqAuthChallenge;
using anari_usd_protocol::ZmqAuthResponse;
using anari_usd_protocol::ZmqAuthResult;

constexpr uint32_t USD_FILE_MAGIC = anari_usd_protocol::ANARI_USD_MAGIC;
constexpr size_t DEFAULT_CHUNK_SIZE = anari_usd_protocol::ANARI_USD_DEFAULT_CHUNK_SIZE;

struct WorkerInfo {
    std::string identity;
    int rank;
    std::string hostname;
    std::string ib_address;
    bool ready;
};

class ZmqBroker {
public:
    explicit ZmqBroker(int workerPort = 5555, int clientPort = 5556);
    ~ZmqBroker();

    bool Initialize(int expectedWorkers);
    void Shutdown();

    bool SendToWorker(const std::string& workerId, const void* data, size_t size);
    bool SendToClient(const std::string& clientId, const void* data, size_t size);
    bool BroadcastToWorkers(const void* data, size_t size);
    bool ReceiveFromWorker(std::string& workerId, std::vector<uint8_t>& data);

    bool ForwardNotificationToClient(const ZmqFileNotification& notification);
    bool ForwardSceneUpdateToClient(const ZmqSceneUpdate& update);

    bool SendFileNotificationToClients(const std::string& filename, uint64_t fileSize, uint64_t timestamp,
                                       uint32_t messageType, const uint64_t* hash128,
                                       const uint64_t* hashPrev128, bool hasOldData);
    bool SendSceneUpdateToClients(uint64_t commitId, uint64_t revision, uint64_t timestamp);

    std::string GetInfiniBandIP();
    bool IsInitialized() const { return initialized_; }
    const std::vector<WorkerInfo>& GetConnectedWorkers() const { return workers_; }

    bool GetPropertyAsInt32(const std::string& propertyName, int32_t& value);
    bool GetPropertyAsString(const std::string& propertyName, std::string& value);

    struct PendingFileTransfer {
        std::string client_id;
        std::shared_ptr<const UsdBridgeMemoryStore::FileEntry> entry;  // immutable snapshot
        uint32_t request_id = 0;
        char filename[256] = {0};
        size_t chunk_size = 0;
        size_t offset = 0;
        bool is_marker = false;  // zero-chunk "complete" (e.g. __frame_complete__)
        std::string marker_name;  // filename for a marker transfer
        std::vector<std::string> files_in_frame;  // frame transfers: remaining files to queue
        int marker_total = 0;  // total file count for the frame marker
    };

private:
    void MessageLoopThread();  // Background thread for message routing
    void SSHReminderThread();  // Periodic SSH command reminder
    void StatusPrinterThread();  // Periodic status table (every 10s)

    void TickPendingTransfers(int maxTransfers);
    void QueueRank0FileTransfer(const std::string& client_id, uint32_t request_id,
                                const char* filename, uint32_t chunk_size);

    // Optional JSON status snapshot (ANARI_USD_STATUS_FILE). Called from the
    // message loop thread, which owns all client/worker state, so no locking
    // is needed. Empty status_file_ disables it entirely.
    void MaybeWriteStatusFile();

    // Password handshake (AUTH_INIT / AUTH_RESPONSE). Returns true when the
    // message was consumed as an auth message.
    bool HandleClientAuth(const std::string& client_id, const zmq::message_t& request);
    void SendAuthResult(const std::string& client_id, int32_t status, const std::string& reason);
    bool ClientAllowed(const std::string& client_id) const;

    std::unique_ptr<zmq::context_t> context_;
    std::unique_ptr<zmq::socket_t> router_;        // Port worker_port_ - for workers (DEALER)
    std::unique_ptr<zmq::socket_t> client_router_; // Port client_port_ - for laptop clients (DEALER)

    int worker_port_;
    int client_port_;
    bool initialized_;

    std::vector<WorkerInfo> workers_;
    std::map<std::string, int> worker_map_;
    std::map<uint32_t, std::string> client_map_;
    std::set<std::string> client_ids_;              // Unique client identities for notifications

    // Password protection. password_ empty = open access (legacy behaviour).
    std::string password_;
    std::set<std::string> authenticated_clients_;   // routing identities that passed the handshake
    std::map<std::string, std::string> client_sessions_;  // routing identity -> user-chosen session id
    std::map<std::string, std::string> client_users_;     // routing identity -> username
    struct PendingAuth {
        std::array<uint8_t, 32> nonce;
        std::string session_id;
        std::string username;
    };
    std::map<std::string, PendingAuth> pending_auth_;

    // Cumulative per-client traffic, for the optional status dashboard.
    struct ClientStats {
        uint64_t bytes = 0;
        uint64_t msgs = 0;
        uint64_t files = 0;
        uint64_t last_ms = 0;     // last broker -> client send
        uint64_t last_rx_ms = 0;  // last client -> broker message (liveness)
    };
    std::map<std::string, ClientStats> client_stats_;
    int expected_workers_ = 0;  // runtime topology: 0 = single process

    struct BroadcastState {
        int pending = 0;
        std::chrono::steady_clock::time_point created;
    };
    std::map<uint32_t, BroadcastState> broadcast_state_;

    std::map<uint32_t, std::chrono::steady_clock::time_point> frame_requests_;

    std::vector<PendingFileTransfer> pending_transfers_;

    std::thread message_loop_thread_;
    std::atomic<bool> message_loop_active_{false};
    std::thread ssh_reminder_thread_;
    std::atomic<bool> ssh_reminder_active_{false};
    std::thread status_printer_thread_;
    std::atomic<bool> status_printer_active_{false};
    std::string broker_ip_;  // Store broker IP for SSH reminder
    std::string status_file_;  // ANARI_USD_STATUS_FILE; empty = disabled
    std::chrono::steady_clock::time_point last_status_write_{};
};

class ZmqWorker {
public:
    ZmqWorker(const std::string& brokerAddress, int rank);
    ~ZmqWorker();

    bool Connect();
    void Disconnect();

    bool ReceiveTask(std::vector<uint8_t>& data);
    bool SendResult(const void* data, size_t size);

    bool CheckForFileRequest(ZmqFileRequest& request, bool blocking = false);
    bool SendFileChunk(uint32_t requestId, const std::string& filename,
                       const void* data, size_t dataSize,
                       uint64_t totalSize, uint64_t offset);
    bool SendFileComplete(uint32_t requestId, const std::string& filename, uint64_t totalSize);
    bool SendNoFile(uint32_t requestId, const std::string& filename);

    bool SendFileNotification(const std::string& filename, uint64_t fileSize, uint64_t timestamp, const uint64_t* hash128 = nullptr);
    bool SendFileNotificationV2(const std::string& filename, uint64_t fileSize, uint64_t timestamp, const uint64_t* hash128, const uint64_t* hashPrev128, bool hasOldData);
    bool SendCommitNotification(const std::string& filename, uint64_t fileSize, uint64_t timestamp, const uint64_t* hash128 = nullptr);

    bool SendSceneUpdate(const ZmqSceneUpdate& update);
    bool SendCommitSceneUpdate(uint64_t commitId, uint64_t revision, uint64_t timestamp);

    std::string GetInfiniBandIP();
    bool IsConnected() const { return connected_; }

private:
    std::string ResolveRank0Address();

    std::unique_ptr<zmq::context_t> context_;
    std::unique_ptr<zmq::socket_t> dealer_;
    std::string broker_address_;
    int rank_;
    bool connected_;

    std::mutex socket_mutex_;
};

} // namespace usd_bridge

#endif // USD_BRIDGE_ZMQ_BROKER_H