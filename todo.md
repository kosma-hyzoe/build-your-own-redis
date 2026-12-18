# TODO

- Handle fragmented and multiple pipelined commands across `recv()` calls.
- Handle partial writes from `send()`.

## Architecture and testability

- Return `std::optional<Value>` from `Dict::get()` so missing keys are distinct from stored empty strings.
- Move expiration checks into `Dict::get()` under its mutex so every caller sees consistent key validity. Allow an explicit `now` parameter for deterministic expiration tests.
- Separate command execution (`processCommand()` and its handlers) from RESP parsing and serialization so the protocol module does not depend on storage.
- Replace `Server`'s dependency on the global `interrupted` flag with explicit shutdown coordination. Keep signal handling at the application boundary and ensure shutdown wakes blocking socket I/O.
- Reclaim completed client workers during server operation so worker resources do not grow with the total number of connections ever accepted.
