#pragma once

namespace Winter
{
// Number of unread PCM bytes to queue; never wraps or queues an empty block.
constexpr int MenuPcmAmount(int Position, int Total, int MaxChunk)
{
    if (Position < 0 || Position >= Total || MaxChunk <= 0)
        return 0;
    const int Remaining = Total - Position;
    return Remaining < MaxChunk ? Remaining : MaxChunk;
}

// City.cpp builds four by four blocks, 2400 cm apart, from -4800 to +4800.
constexpr int DistrictBlock(double X, double Y)
{
    if (!(X >= -4800. && X < 4800. && Y >= -4800. && Y < 4800.))
        return -1;
    return static_cast<int>((X + 4800.) / 2400.) * 4 +
           static_cast<int>((Y + 4800.) / 2400.);
}
} // namespace Winter
