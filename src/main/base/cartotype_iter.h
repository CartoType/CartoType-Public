/*
cartotype_iter.h
Copyright (C) 2004-2026 CartoType Ltd.
See www.cartotype.com for more information.
*/

#pragma once

#include <cartotype_types.h>
#include <cartotype_errors.h>
#include <vector>

namespace CartoTypeCore
{

/** A position class that handles states of iterators that might perform folding or normalisation. */
struct IteratorPosition
    {
    /** The less-than-or-equal operator. */
    bool operator<=(const IteratorPosition& aOther) const { return Position < aOther.Position || (Position == aOther.Position && Index <= aOther.Index); }
    /** The greater-than operator. */
    bool operator>(const IteratorPosition& aOther) const { return !(*this <= aOther); }

    /** The character position in the text. */
    size_t Position = 0;
    /** The position in any expansion caused by changing case or normalisation. */
    size_t Index = 0;
    };

/** A range of positions returned by functions to find substrings inside strings. */
struct IteratorRange
    {
    /** Returns true if the range is empty. */
    bool IsEmpty() const noexcept { return End <= Start; }
    /** Returns true if the range spans the whole of the text. */
    bool IsFull() const noexcept { return AtEnd && Start.Position == 0 && Start.Index == 0; }

    /** The inclusive start of the range. */
    IteratorPosition Start;
    /** The exclusive end of the range. */
    IteratorPosition End;
    /** True if the end position is the end of the text. */
    bool AtEnd = false;
    };

/** The iterator interface provides a sequence of objects of any type. */
template<class T> class MIter
    {
    public:
    /**
    Gets the next object. Returns KErrorNone if an object was retrieved,
    KErrorEndOfData if there are no more objects, or some other result code
    if there was a different type of error.
    */
    virtual Result Next(T& aValue) = 0;
    /**
    Backs up one position if possible so that the next call to Next
    returns the same object as the previous call.
    */
    virtual void Back() = 0;
    /** Returns the current position in the source text. */
    virtual IteratorPosition Position() = 0;
    /** Goes to a position. To be valid, the position must previously have been returned by Position(). */
    virtual void Seek(const IteratorPosition& aPosition) = 0;
    };

} // namespace CartoTypeCore

