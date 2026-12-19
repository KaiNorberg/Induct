#pragma once

#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/**
 * @file utf8.h
 * @brief UTF-8 utilities
 * @defgroup utf8 UTF-8
 *
 * @see [utf-8(7) — Linux manual page](https://man7.org/linux/man-pages/man7/utf-8.7.html)
 * @see [UTF-8](https://en.wikipedia.org/wiki/UTF-8)
 * 
 * @{
 */

/**
 * @brief The replacement character, U+FFFD.
 */
#define INDUCT_UTF8_REPLACEMENT 0xFFFDu

/**
 * @brief Decode one UTF-8 code point from a byte range.
 *
 * @param string Pointer to the byte range to decode. Must not be `NULL`.
 * @param length Number of available bytes at `string`.
 * @param outCodepoint Output pointer receiving the decoded code point or `INDUCT_UTF8_REPLACEMENT`.
 * Must not be `NULL`.
 * @param outLength Output pointer receiving the number of bytes consumed. Must not be `NULL`.
 * @return `true` if a valid code point was decoded, `false` when the range is empty or the sequence
 * is malformed.
 */
static inline bool induct_utf8_decode(const char* string, size_t length, uint32_t* outCodepoint, size_t* outLength)
{
    assert(string != NULL);
    assert(outCodepoint != NULL);
    assert(outLength != NULL);

    if (length == 0)
    {
        *outCodepoint = 0;
        *outLength = 0;
        return false;
    }

    const uint8_t* bytes = (const uint8_t*)string;
    const uint8_t first = bytes[0];

    if (first < 0x80u)
    {
        *outCodepoint = first;
        *outLength = 1;
        return true;
    }

    size_t required = 0;
    uint32_t codepoint = 0;
    uint8_t secondMin = 0x80u;
    uint8_t secondMax = 0xBFu;

    if (first >= 0xC2u && first <= 0xDFu)
    {
        required = 2;
        codepoint = (uint32_t)(first & 0x1Fu);
    }
    else if (first >= 0xE0u && first <= 0xEFu)
    {
        required = 3;
        codepoint = (uint32_t)(first & 0x0Fu);
        if (first == 0xE0u)
        {
            secondMin = 0xA0u;
        }
        else if (first == 0xEDu)
        {
            secondMax = 0x9Fu;
        }
    }
    else if (first >= 0xF0u && first <= 0xF4u)
    {
        required = 4;
        codepoint = (uint32_t)(first & 0x07u);
        if (first == 0xF0u)
        {
            secondMin = 0x90u;
        }
        else if (first == 0xF4u)
        {
            secondMax = 0x8Fu;
        }
    }
    else
    {
        *outCodepoint = INDUCT_UTF8_REPLACEMENT;
        *outLength = 1;
        return false;
    }

    if (length < required)
    {
        *outCodepoint = INDUCT_UTF8_REPLACEMENT;
        *outLength = 1;
        return false;
    }

    const uint8_t second = bytes[1];
    if (second < secondMin || second > secondMax)
    {
        *outCodepoint = INDUCT_UTF8_REPLACEMENT;
        *outLength = 1;
        return false;
    }

    codepoint = (codepoint << 6) | (uint32_t)(second & 0x3Fu);

    for (size_t i = 2; i < required; i++)
    {
        const uint8_t next = bytes[i];
        if ((next & 0xC0u) != 0x80u)
        {
            *outCodepoint = INDUCT_UTF8_REPLACEMENT;
            *outLength = 1;
            return false;
        }

        codepoint = (codepoint << 6) | (uint32_t)(next & 0x3Fu);
    }

    *outCodepoint = codepoint;
    *outLength = required;
    return true;
}

/**
 * @brief Encode one Unicode scalar value as UTF-8.
 *
 * @param codepoint Unicode scalar value to encode.
 * @param out Output buffer receiving the encoded bytes. Must not be `NULL`.
 * @return The number of bytes written (1 to 4), or 0 if `codepoint` is not a valid scalar value.
 */
static inline size_t induct_utf8_encode(uint32_t codepoint, char out[4])
{
    assert(out != NULL);

    if (codepoint <= 0x7Fu)
    {
        out[0] = (char)codepoint;
        return 1;
    }

    if (codepoint >= 0xD800u && codepoint <= 0xDFFFu)
    {
        return 0;
    }

    if (codepoint <= 0x7FFu)
    {
        out[0] = (char)(0xC0u | (codepoint >> 6));
        out[1] = (char)(0x80u | (codepoint & 0x3Fu));
        return 2;
    }

    if (codepoint <= 0xFFFFu)
    {
        out[0] = (char)(0xE0u | (codepoint >> 12));
        out[1] = (char)(0x80u | ((codepoint >> 6) & 0x3Fu));
        out[2] = (char)(0x80u | (codepoint & 0x3Fu));
        return 3;
    }

    if (codepoint <= 0x10FFFFu)
    {
        out[0] = (char)(0xF0u | (codepoint >> 18));
        out[1] = (char)(0x80u | ((codepoint >> 12) & 0x3Fu));
        out[2] = (char)(0x80u | ((codepoint >> 6) & 0x3Fu));
        out[3] = (char)(0x80u | (codepoint & 0x3Fu));
        return 4;
    }

    return 0;
}

/**
 * @brief Validate a UTF-8 byte range.
 *
 * Checks that every byte in `string[0..length)` is part of a valid, shortest-form UTF-8 sequence.
 * An empty range is valid. U+0000 bytes are valid code points.
 *
 * @param string Pointer to the byte range to validate. Must not be `NULL`.
 * @param length Number of bytes to validate.
 * @return `true` if the entire range is valid UTF-8, `false` otherwise.
 */
static inline bool induct_utf8_validate(const char* string, size_t length)
{
    assert(string != NULL);

    size_t offset = 0;
    while (offset < length)
    {
        uint32_t codepoint = 0;
        size_t consumed = 0;
        if (!induct_utf8_decode(string + offset, length - offset, &codepoint, &consumed))
        {
            return false;
        }
        offset += consumed;
    }

    return true;
}

/**
 * @brief Find the start of the code point immediately before an offset.
 *
 * @param string Pointer to the byte range. Must not be `NULL`.
 * @param length Length of the byte range.
 * @param position Offset identifying the end of the code point to step back from.
 * @return The offset of the preceding code point, or 0 when `position` is 0.
 */
static inline size_t induct_utf8_prev(const char* string, size_t length, size_t position)
{
    assert(string != NULL);
    assert(position <= length);

    if (position == 0)
    {
        return 0;
    }

    const uint8_t* bytes = (const uint8_t*)string;
    size_t candidate = position - 1;
    while (candidate > 0 && (bytes[candidate] & 0xC0u) == 0x80u)
    {
        candidate--;
    }

    uint32_t codepoint = 0;
    size_t consumed = 0;
    if (!induct_utf8_decode(string + candidate, length - candidate, &codepoint, &consumed) ||
        consumed != position - candidate)
    {
        return position - 1;
    }

    return candidate;
}

/** @} */
