#pragma once
#include <functional>
class Ticker { public: typedef std::function<void(void)> callback_function_t; void attach(float, callback_function_t){} void detach(){} };
