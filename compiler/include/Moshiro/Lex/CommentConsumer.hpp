#pragma once

#include "Moshiro/Lex/Comment.hpp"

namespace Moshiro {

class CommentConsumer {
public:
    CommentConsumer() = default;
    virtual ~CommentConsumer() = default;

    CommentConsumer(const CommentConsumer&) = delete;
    CommentConsumer& operator=(const CommentConsumer&) = delete;

    CommentConsumer(CommentConsumer&&) = delete;
    CommentConsumer& operator=(CommentConsumer&&) = delete;

    virtual void Consume(const Comment& comment) = 0;
};

} // namespace Moshiro
