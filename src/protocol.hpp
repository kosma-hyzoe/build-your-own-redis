#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "Dict.hpp"
#include "common.hpp"

enum class CommandType {
    Unknown,
    Ping,
    Echo,
    Set,
    Get,
    Rpush,
    Lrange
};

struct Command {
    CommandType type = CommandType::Unknown;
    std::vector<std::string> args;
};

struct RespValue {
    enum class Type {
        SimpleString,
        BulkString,
        Array,
        Integer,
        NullBulkString,
        Error
    };

    Type type;
    std::string value;
    std::vector<RespValue> values;
};

namespace protocol {
namespace errors {
// Internal RESP parser errors
inline constexpr char invalidLength[] = "Invalid RESP length";
inline constexpr char invalidArray[] = "Invalid or incomplete RESP array";
inline constexpr char invalidBulkString[] = "Invalid or incomplete RESP bulk string";

// Documented Redis RESP2 simple errors (formatted without leading '-' or
// trailing CRLF)
inline constexpr char wrongType[] =
    "WRONGTYPE Operation against a key holding the wrong kind of value";
inline constexpr char invalidDuration[] = "ERR value is not an integer or out of range";
inline constexpr char notAnInteger[] = "ERR value is not an integer or out of range";
inline constexpr char notAFloat[] = "ERR value is not a valid float";
inline constexpr char syntaxError[] = "ERR syntax error";
inline constexpr char noSuchKey[] = "ERR no such key";
inline constexpr char indexOutOfRange[] = "ERR index out of range";
inline constexpr char dbIndexOutOfRange[] = "ERR DB index is out of range";
inline constexpr char valueOutOfRangePositive[] = "ERR value is out of range, must be positive";
inline constexpr char bitOffsetInvalid[] = "ERR bit offset is not an integer or out of range";
inline constexpr char bitValueInvalid[] = "ERR bit is not an integer or out of range";
inline constexpr char stringExceedsMaxSize[] =
    "ERR string exceeds maximum allowed size (proto-max-bulk-len)";
inline constexpr char protocolError[] = "ERR Protocol error";
inline constexpr char echoArgumentCount[] = "ERR wrong number of arguments for 'echo' command";
inline constexpr char wrongArgCountFmt[] = "ERR wrong number of arguments for '{}' command";
inline constexpr char unknownCommandFmt[] = "ERR unknown command '{}'";
inline constexpr char invalidExpireTimeFmt[] = "ERR invalid expire time in '{}' command";
inline constexpr char unknownResponse[] = "ERR unknown error";

// Transaction errors (RESP2)
inline constexpr char execAbort[] = "EXECABORT Transaction discarded because of previous errors.";
inline constexpr char execWithoutMulti[] = "ERR EXEC without MULTI";
inline constexpr char discardWithoutMulti[] = "ERR DISCARD without MULTI";
inline constexpr char multiNested[] = "ERR MULTI calls can not be nested";
inline constexpr char watchInsideMulti[] = "ERR WATCH inside MULTI is not allowed";

// Stream errors (RESP2)
inline constexpr char streamIdTooSmall[] =
    "ERR The ID specified in XADD is equal or smaller than the target stream "
    "top item";
inline constexpr char streamIdZero[] = "ERR The ID specified in XADD must be greater than 0-0";
inline constexpr char invalidStreamId[] =
    "ERR Invalid stream ID specified as stream command argument";

// Auth / ACL errors (RESP2)
inline constexpr char noAuth[] = "NOAUTH Authentication required.";
inline constexpr char wrongPass[] = "WRONGPASS invalid username-password pair or user is disabled.";
inline constexpr char noPerm[] = "NOPERM this user has no permissions to run the requested command";

// Server state, persistence, scripting, replication, and cluster errors (RESP2)
inline constexpr char oom[] = "OOM command not allowed when used memory > 'maxmemory'.";
inline constexpr char loading[] = "LOADING Redis is loading the dataset in memory";
inline constexpr char busy[] =
    "BUSY Redis is busy running a script. You can only call SCRIPT KILL or "
    "SHUTDOWN NOSAVE.";
inline constexpr char noScript[] = "NOSCRIPT No matching script. Please use EVAL.";
inline constexpr char readOnly[] = "READONLY You can't write against a read only replica.";
inline constexpr char masterDown[] = "MASTERDOWN Link with MASTER is down and "
                                     "replica-serve-stale-data is set to 'no'.";
inline constexpr char noReplicas[] = "NOREPLICAS Not enough good replicas to write.";
inline constexpr char misconf[] = "MISCONF Redis is configured to save RDB "
                                  "snapshots, but it's currently unable "
                                  "to persist to disk. Commands that may "
                                  "modify the data set are disabled, because "
                                  "this instance is configured to report "
                                  "errors during writes if RDB snapshotting "
                                  "fails (stop-writes-on-bgsave-error option). "
                                  "Please check the Redis logs for "
                                  "details about the RDB error.";
inline constexpr char busyKey[] = "BUSYKEY Target key name already exists.";
inline constexpr char crossSlot[] = "CROSSSLOT Keys in request don't hash to the same slot";
inline constexpr char clusterDown[] = "CLUSTERDOWN The cluster is down";
inline constexpr char tryAgain[] = "TRYAGAIN Multiple keys request during rehashing of slot";
} // namespace errors

Command parseCommand(const char* buffer, std::size_t bytes_received);
RespValue processCommand(const Command& command, Dict& dict);
std::string dumpResp(const RespValue& value);
} // namespace protocol
