# Delta Exchange India market-data integration

Primary source: [Official Delta Exchange API documentation](https://docs.delta.exchange/).

## Public market-data protocol

- Public WebSocket endpoint: `wss://public-socket.india.delta.exchange`
- Spot symbol candidate: `BTC_INR`
- Order-book channel: `ob_updates`
- Subscribe with `type=subscribe`, channel name `ob_updates`, and the exact symbol in the symbols array.
- The channel sends an initial `action=snapshot`, followed by `action=update` messages.
- `a` contains asks and `b` contains bids; each level is [price, size].
- `seq` must increase by exactly one for every update. On a gap, resubscribe and start from a new snapshot.
- `action=error` means the client should resubscribe after a short delay.
- The exchange documents a CRC32 checksum over the top ten ask and bid levels.

## Implemented in this repository

- `DeltaBookDecoder` creates the exact-symbol `ob_updates` subscription JSON.
- It parses snapshot/update/error messages and ignores unrelated channel messages.
- It rejects unexpected symbols, malformed levels, non-positive prices, negative sizes, and missing/invalid sequence numbers.
- It normalizes Delta's sequence number into the existing internal book interface: previous ID = seq - 1, current ID = seq.
- The local `OrderBook` now requires a strictly contiguous sequence increment.
- Receive timestamps are supplied by the caller and should come from a monotonic local clock.

## Checksum utility status

- `delta_crc32` implements standard IEEE CRC32 and is covered by the `123456789` reference vector.
- `delta_checksum_payload` preserves raw decimal strings and formats the top ten asks, `|`, and top ten bids without converting through floating point.
- `DeltaBookDecoder` now retains raw price/size strings and parses the unsigned `cs` field.
- `DeltaRawOrderBook` maintains a complete sorted raw-string mirror, applies snapshots and contiguous deltas, verifies every supplied checksum, and invalidates itself on gaps or mismatches.
- The raw mirror is tested with snapshot, incremental update, raw-format preservation, and checksum-mismatch cases. The existing strategy-facing double book remains separate; the application must require both books to accept a message before using it for quoting.

## Not yet implemented / required before production feed use

1. A real TLS WebSocket transport, reconnect loop, and heartbeat supervision.
2. Wire `DeltaRawOrderBook` into the feed/session layer so the strategy-facing book is updated only after raw checksum verification succeeds.
3. Live product discovery from `GET /v2/products?contract_types=spot&states=live`, verifying BTC_INR is live and parsing current tick/quantity/minimum constraints.
4. Runtime validation of the actual spot quantity units and level size semantics.
5. Integration test against a read-only public market-data session.

No credentials are needed for public market data. Do not create or commit trading keys. No private endpoints or live order submission are implemented.
