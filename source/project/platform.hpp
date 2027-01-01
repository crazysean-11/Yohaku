#pragma once
#include <functional>
#include <string>
#include <ctime>
namespace kotoba {
// Host supplies time, dialogs and file interactions. Draw via Paper::items, input via tap.
struct Platform {
 std::function<long long()> clock=[](){return std::time(nullptr);};
 std::function<void(std::string)> action;
};
}
