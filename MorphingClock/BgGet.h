// One small HTTP GET in the background. HTTPClient waits for the server and freezes the clock
// while it does; this uses lwIP callbacks, so loop() keeps running and only polls for the result.
// One request at a time, plain HTTP on port 80.
#pragma once
#include <stddef.h>

enum BgState { BG_IDLE, BG_BUSY, BG_DONE, BG_FAILED };

bool bgGetStart(const char* host, const char* path, size_t maxBytes);   // false = could not start
BgState bgGetPoll();        // call from loop(); BG_FAILED after 10 s without a complete answer
const char* bgGetBody();    // after BG_DONE: the body, or nullptr if the status was not 200
void bgGetStop();           // cancel or finish: closes the connection and frees the memory
