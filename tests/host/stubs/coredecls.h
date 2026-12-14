#pragma once
#include <functional>
using BoolCB = std::function<void(bool)>; using TrivialCB = std::function<void()>;
void settimeofday_cb (BoolCB&& cb); void settimeofday_cb (const BoolCB& cb); void settimeofday_cb (const TrivialCB& cb);
