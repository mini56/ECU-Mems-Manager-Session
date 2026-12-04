#ifndef MEMS_MANAGER_AUTO_CONNECT_H
#define MEMS_MANAGER_AUTO_CONNECT_H
#include "serial_adapters.h"
#include "protocol_catalogue.h"
#include "session_timeouts.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Separate engine diagnostic session. Same worker thread must open, use and
 * close it. Cancellation predicate may observe an atomic flag from the caller.
 * Callbacks are synchronous and must not reenter or destroy this session. */
typedef struct mems_manager_auto_session mems_manager_auto_session;
typedef bool (*mems_manager_auto_cancel_fn)(void *user);
typedef void (*mems_manager_auto_trace_fn)(void *user,int direction,
    uint64_t tick_ms,const uint8_t *bytes,size_t length);
/* Legacy family deliberately groups 1.2/1.3/1.6 until subtype is proven. */
typedef enum mems_manager_auto_family {
    MEMS_MANAGER_AUTO_UNKNOWN=0, MEMS_MANAGER_AUTO_ROSCO_1X=1,
    MEMS_MANAGER_AUTO_19=19, MEMS_MANAGER_AUTO_2J=20,
    MEMS_MANAGER_AUTO_3=30
} mems_manager_auto_family;
typedef enum mems_manager_auto_result {
    MEMS_MANAGER_AUTO_OK=0, MEMS_MANAGER_AUTO_INVALID=1,
    MEMS_MANAGER_AUTO_ENUMERATION_FAILED=2, MEMS_MANAGER_AUTO_NO_PORT=3,
    MEMS_MANAGER_AUTO_NO_ECU=4, MEMS_MANAGER_AUTO_CANCELLED=5,
    MEMS_MANAGER_AUTO_RESOURCE_FAILED=6
} mems_manager_auto_result;
/* Available protocol implementations, not proof of ECU-specific permissions
 * or sensor support. No operations are executed by this query. */
enum {
    MEMS_MANAGER_AUTO_CAP_LEGACY_READ=1u,
    MEMS_MANAGER_AUTO_CAP_FRAMED_READ=2u,
    MEMS_MANAGER_AUTO_CAP_DTC=4u,
    MEMS_MANAGER_AUTO_CAP_KEEPALIVE=8u,
    MEMS_MANAGER_AUTO_CAP_WIRE_TRACE=16u
};
typedef struct mems_manager_auto_identity {
    mems_manager_serial_adapter adapter;
    uint32_t family;
    uint8_t d0_id[4];
    uint8_t has_d0_id;
    uint8_t local_echo;
    uint8_t reserved[2];
} mems_manager_auto_identity;
/* Enumerate and try the four engine protocols in build 322 order.
 * If discovery grows and a later refresh/allocation fails, already
 * returned ports remain eligible for a real handshake. If none answers,
 * return the discovery error, not NO_ECU for an incomplete port list.
 * On failure *out_session is NULL and every attempted port is released.
 * Never auto-probes RC5 or Lucas 5AS, never clears DTC, never tunes ECU.
 * Byte trace covers auto-session engine protocols, including legacy wake bytes.
 * On failed connection without an external trace callback, retained FIFO
 * bytes are appended to the existing opt-in file before the FIFO is freed.
 * That fallback records file-write time, not the original monotonic tick.
 * A successful connection keeps its FIFO for the caller to drain.
 * Electrical BREAK transitions are not byte events.
 * Legacy blocking calls can only check cancellation between operations. */
ROSCO_API bool mems_manager_auto_connect(const char *preferred_device,
    mems_manager_auto_session **out_session,mems_manager_auto_cancel_fn cancelled,
    mems_manager_auto_trace_fn trace,void *user,mems_manager_auto_result *result);
/* Explicit physical cable selection, restricted to one normalized COM port
 * (COM1..COM65535); accepts the same lossless aliases as enumeration.
 * Unlike automatic
 * historical discovery, never probes a different port or incompatible
 * cable family. K-Line order: 1.9, 2J, 3. ROSCO cable: only legacy 1.x.
 * USB chipset is not proof of the physical cable. The caller must select
 * the correct cable; the actual ECU handshake still establishes family.
 * Windows enumeration is optional metadata in this explicit-port API:
 * absent/failed enumeration does not prevent the selected port from being
 * tried. The fallback is marked configured, not detected by Windows. */
enum { MEMS_MANAGER_CABLE_ROSCO=1u,MEMS_MANAGER_CABLE_KLINE=2u };
ROSCO_API bool mems_manager_auto_connect_on_port(const char *port,uint8_t cable,
    mems_manager_auto_session **out_session,mems_manager_auto_cancel_fn cancelled,
    mems_manager_auto_trace_fn trace,void *user,mems_manager_auto_result *result);
ROSCO_API bool mems_manager_get_session_identity(
    const mems_manager_auto_session *session,mems_manager_auto_identity *identity);
ROSCO_API mems_manager_auto_family mems_manager_get_session_family(
    const mems_manager_auto_session *session);
ROSCO_API uint32_t mems_manager_get_session_capabilities(
    const mems_manager_auto_session *session);
/* Owner thread only. Closing during an active operation is ignored;
 * the owner must call again after the operation returns. */
ROSCO_API void mems_manager_disconnect_auto(mems_manager_auto_session *session);
/* Operations on the same opaque session, without reopening the port.
 * All except cancel_current run on its owner thread. Output is only
 * committed on success. Legacy output uses existing ROSCO ABI/units.
 * DTC for 1.x/1.9 is carried in mems_data; framed DTC uses raw payload.
 * For 3, bare 58 and partial DTC tails are preserved; a successful read
 * is not proof of a complete list (require n>=2 and (n-2)%3==0).
 * For 2J, variant-specific completeness is separate.
 * Framed calls require capacity >= 2 (>=1 for MEMS 3 DTC only);
 * the full reply must fit. A 255-byte
 * buffer accepts the maximum protocol payload. If a valid reply is larger
 * than capacity, return false with INVALID status and leave outputs intact.
 */
ROSCO_API bool mems_manager_auto_read_legacy(mems_manager_auto_session *s,mems_data *data);
/* Paired raw and field-presence read on the same legacy auto-session.
 * On an accepted operation, both outputs contain its evidence even on
 * partial failure or cancellation. Return true only on complete success.
 * Pre-I/O rejection leaves outputs unchanged. Buffers must not overlap.
 * No extra requests beyond the existing paired read; no profile gate.
 * This paired operation updates individual-read observations; it does not
 * replace the most recent individual raw-reply cache. */
ROSCO_API bool mems_manager_auto_read_legacy_partial(mems_manager_auto_session *s,
    mems_raw_frames* raw,mems_legacy_measurements* out);
/* Same normal-mode legacy session, one 80 or 7D packet, with no identity
 * catalogue or paired-frame requirement. Capacity >= 1; full announced
 * payload must fit. Other families are unsupported. Cancellation and
 * transport failure leave output and length unchanged. A successful raw
 * read does not prove a specific measurement or DTC interpretation. */
ROSCO_API bool mems_manager_auto_read_legacy_frame(mems_manager_auto_session *s,uint8_t command,
    uint8_t* raw,size_t capacity,size_t* length);
ROSCO_API bool mems_manager_auto_read_measurement(mems_manager_auto_session *s,uint8_t id,
    uint8_t *raw,size_t capacity,size_t *length,mems_codec_measurements *metrics);
/* One existing framed read, automatically projected with the detected
 * family-specific full decoder. The common evidence container includes
 * the complete reply, even for an unknown ID or no complete field.
 * No firmware profile, second request, or caller raw-buffer size needed.
 * Legacy engine families remain on their separate legacy read API.
 * False leaves output unchanged; received evidence remains available
 * through the existing raw-reply and transport-status getters. */
ROSCO_API bool mems_manager_auto_read_measurement_full(mems_manager_auto_session *s,uint8_t id,
    mems_2j_full_measurements *out);
ROSCO_API bool mems_manager_auto_read_faults(mems_manager_auto_session *s,
    uint8_t *raw,size_t capacity,size_t *length);
ROSCO_API bool mems_manager_auto_keepalive(mems_manager_auto_session *s);
/* Cross-thread request only while an operation is active; the caller must
 * keep s alive. No forced COM close. Legacy operations finish their blocking
 * call, then report cancellation; native framed calls check the predicate.
 * Connect uses the predicate supplied to auto_connect (s not yet published).
 * Once observed, predicate cancellation remains active for the current
 * operation, including all connection probes; the next operation may proceed.
 */
ROSCO_API bool mems_manager_cancel_current(mems_manager_auto_session *s);
typedef enum mems_manager_transport_status {
    MEMS_MANAGER_TRANSPORT_OK=0, MEMS_MANAGER_TRANSPORT_INVALID=1,
    MEMS_MANAGER_TRANSPORT_UNSUPPORTED=2, MEMS_MANAGER_TRANSPORT_CANCELLED=3,
    MEMS_MANAGER_TRANSPORT_LEGACY_FAILURE=4, MEMS_MANAGER_TRANSPORT_NATIVE_FAILURE=5
} mems_manager_transport_status;
typedef struct mems_manager_transport_error {
    uint32_t status,family,native_status;
    uint8_t has_native_status,negative_response_code,has_timing,reserved;
    uint32_t duration_ms;
} mems_manager_transport_error;
/* Last completed generic operation, including failure. Native status is
 * the original 2J/3 enum when the underlying transaction ran, including
 * native success followed by generic output-capacity or validation failure.
 * If no new native exchange started, no historical native result or NRC
 * is attributed to the call (has_native_status=0).
 * The generic status independently describes the public operation.
 * Legacy failure has no invented negative response or OS error.
 * Duration is elapsed host operation time (not isolated ECU latency).
 */
ROSCO_API bool mems_manager_get_transport_error(const mems_manager_auto_session *s,
    mems_manager_transport_error *out);
ROSCO_API bool mems_manager_get_response_timing(const mems_manager_auto_session *s,
    uint32_t *duration_ms);
/* Observations from successful operations and independently verified raw
 * replies on this connected session only. A positive read counts even
 * when capacity, cancellation, deadline or an incomplete pair prevents
 * successful publication. A 2J 21/19 reply is evidence for both framed
 * reading and DTC reading, regardless of which public read was used.
 * These are not command permissions, sensor availability or proof of a
 * complete DTC list. A legacy read with a received DTC octet also supplies
 * DTC observation evidence, not proof of a complete fault list.
 * observed is cumulative; last_attempted/last_success describe the latest
 * operation (zero before any operation); last_success still requires a
 * successful public call. Unknown remains unknown.
 * Existing get_session_capabilities retains its original meaning and ABI. */
typedef struct mems_manager_session_observations {
    uint32_t available,observed,last_attempted,last_success;
} mems_manager_session_observations;
ROSCO_API bool mems_manager_get_session_observations(const mems_manager_auto_session *s,
    mems_manager_session_observations *out);
/* Monotonic host timestamps of actual serial trace callbacks, not ECU
 * internal latency or electrical start/end times. Echo bytes are included.
 * first_rx_after_tx is the first RX callback after the first TX callback.
 * Multiple requests can occur in one operation; no request/reply association
 * is inferred. Event counts are callbacks, not frames. Timestamp zero is valid.
 * Independent of trace FIFO retention and draining. No active-operation read.
 * Complete means an operation finished, not that its ECU response succeeded. */
enum { MEMS_WIRE_HAS_TX=1u,MEMS_WIRE_HAS_RX=2u,MEMS_WIRE_HAS_RX_AFTER_TX=4u,
       MEMS_WIRE_NON_MONOTONIC=8u };
typedef struct mems_manager_wire_timing {
    uint64_t first_tx_ms,last_tx_ms,first_rx_ms,last_rx_ms,first_rx_after_tx_ms;
    uint64_t tx_bytes,rx_bytes,tx_events,rx_events;
    uint32_t flags,operation_status,host_duration_ms;
    uint32_t reserved;
} mems_manager_wire_timing;
ROSCO_API bool mems_manager_get_wire_timing(const mems_manager_auto_session *s,
    mems_manager_wire_timing *out);
/* Last native 2J/3 exchange belonging to the most recent generic operation.
 * False for legacy, pre-I/O rejection, or no new native exchange. The
 * sample reports wire result, separately from generic operation result. */
ROSCO_API bool mems_manager_auto_get_exchange_timing(const mems_manager_auto_session *s,mems_manager_exchange_timing *out);
/* Per-command observations of explicitly requested raw reads. These are
 * evidence from this session, not a model allowlist or command permission.
 * service/id: legacy 80/0 or 7D/0; framed 21/id; MEMS3 18/0.
 * A 2J dedicated DTC read and 21/19 share the same record.
 * Legacy observed DTC capability records receipt of at least one actual
 * DTC octet (80/0D or 7D/05), not a proven circuit meaning or complete list.
 * This does not change last_attempted/last_success for a legacy read.
 * Attempts count accepted calls to the underlying read, not guaranteed TX.
 * Positive counts a valid raw response even when the caller's output
 * buffer is too small or publication was cancelled. A terminal native
 * negative is distinct from transport/other failures, even when the call
 * timed out or was cancelled after receiving the negative reply. Neither a positive
 * raw payload nor a negative response proves semantic support/absence.
 * The last status describes the whole call; last_payload_length is zero
 * unless the last attempt produced a valid raw reply.
 * A supported but unattempted command returns an all-zero observation.
 * No acquisition, retry or blacklist is performed by this query.
 * Both historical and explicitly raw paired reads count 80 and, only if
 * 80 was coherent, 7D. The whole pair's call status is retained for each.
 * A valid short reply is positive evidence even when the historical full
 * mems_data layout cannot be published. Neither paired read replaces the
 * last individual raw-reply cache. */
typedef struct mems_manager_read_observation {
    uint64_t attempts,positive,negative,other;
    uint32_t last_status,last_native_status;
    uint16_t last_payload_length;
    uint8_t has_native_status,negative_code;
} mems_manager_read_observation;
ROSCO_API bool mems_manager_auto_get_read_observation(const mems_manager_auto_session *s,
    uint8_t service,uint8_t id,mems_manager_read_observation *out);
#define MEMS_MANAGER_TRACE_BYTES 512u
/* Historical sizing recommendation, not a retention limit. */
#define MEMS_MANAGER_TRACE_EVENTS 256u
typedef struct mems_manager_trace_event {
    uint64_t sequence,tick_ms,dropped_total;
    uint32_t family;
    char port[16];
    uint16_t length;
    uint8_t direction,reserved;
    uint8_t bytes[MEMS_MANAGER_TRACE_BYTES];
} mems_manager_trace_event;
/* Consume oldest retained TX/RX event. FIFO grows as evidence arrives;
 * no fixed event limit. Allocation failure drops only the new chunk,
 * with sequence/dropped_total exposing the gap. Drain regularly to bound
 * memory use; disconnect and explicit clear release storage.
 * Failed probe events retain their
 * own family/port. All engine protocols through this auto-session API.
 * Caller persists auto-session events to file. Direct legacy calls outside
 * the auto-session retain the existing opt-in Manager file trace.
 * Clear discards queued events and resets loss counter, not sequence.
 */
ROSCO_API bool mems_manager_get_next_trace_event(mems_manager_auto_session *s,
    mems_manager_trace_event *out);
ROSCO_API void mems_manager_clear_trace(mems_manager_auto_session *s);
/* Independently report lost chunks even if the FIFO is empty, including
 * allocation failure on every chunk. Owner thread, between operations.
 * All outputs required and distinct. Clear resets queued/dropped, not sequence. */
ROSCO_API bool mems_manager_auto_get_trace_counts(const mems_manager_auto_session* s,
    uint64_t* sequence,uint64_t* queued,uint64_t* dropped);
/* Last native matching checksum-valid payload of the most recent generic
 * operation, including negative and pending responses, even on failure.
 * Sequence must match the exchange timing of that operation. Native
 * wire/call results are distinct from the generic transport status.
 * No I/O. False leaves output unchanged. Legacy sessions use raw APIs. */
ROSCO_API bool mems_manager_auto_get_framed_reply(const mems_manager_auto_session* s,
    mems_manager_framed_reply* out);
/* Configures only the already-connected port/session, owner thread only.
 * No handshake timing changes and no changes to legacy Manager APIs.
 * No fixed millisecond quota. Ordinary total timeouts must be nonzero
 * and representable for the transport's maximum transfer. Win32 immediate
 * read and bounded first-byte modes are also accepted. Driver may reject
 * unsupported values. Synchronous OS I/O can delay cancellation until return.
 * 2J/3 response override is per request, not a hard bound on OS I/O.
 * Legacy response_ms must be 0.
 * Preserve defaults by reading settings before changing individual fields. */
ROSCO_API bool mems_manager_set_session_timeouts(mems_manager_auto_session *s,
    const mems_manager_session_timeouts *timeouts);
ROSCO_API bool mems_manager_get_session_timeouts(mems_manager_auto_session *s,
    mems_manager_session_timeouts *timeouts);
/* Most recent accepted individual raw read (80/7D, 21/id, or 18/0).
 * A coherent reply survives caller-buffer failure, late cancellation or
 * a native deadline when that receiver has retained a matching terminal
 * positive reply for the same exchange. operation_status retains the
 * actual call result. No new ECU request.
 * A subsequent raw read with reported transmitted bytes but without a
 * valid reply invalidates it. Pre-I/O rejected calls, zero-byte failed
 * transmissions and non-raw operations do not change this record.
 * The preserved record retains the historical operation's own status.
 * This is raw evidence, not proof of interpretation or session health. */
typedef struct mems_manager_raw_reply {
    uint32_t family,operation_status;
    uint16_t length;
    uint8_t service,id,bytes[MEMS_CODEC_MAX_PAYLOAD];
} mems_manager_raw_reply;
ROSCO_API bool mems_manager_auto_get_last_raw_reply(const mems_manager_auto_session *s,
    mems_manager_raw_reply *out);
/* Original evidence of the latest paired legacy read (historical or
 * partial API), even when full mems_data publication failed. No new I/O.
 * Length zero denotes an absent side; status belongs to that acquisition.
 * A later paired transmission without any coherent packet invalidates it.
 * A pre-I/O failure or an individual read does not replace this record.
 * The two required outputs must not overlap. False leaves them unchanged. */
ROSCO_API bool mems_manager_auto_get_last_legacy_pair(const mems_manager_auto_session* s,
    mems_raw_frames* frames,uint32_t* operation_status);
#ifdef __cplusplus
}
#endif
#endif
