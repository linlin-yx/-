#include "biz/handler_factory.h"
#include "biz/handlers/unknown_handler.h"

void HandlerFactory::Register(const std::string& cmd, Creator creator) {
    creators_[cmd] = std::move(creator);
}

std::unique_ptr<IHandler> HandlerFactory::Create(const std::string& cmd) const {
    auto it = creators_.find(cmd);
    if (it == creators_.end()) {
        return std::unique_ptr<IHandler>(new UnknownHandler());
    }
    return (it->second)();
}
