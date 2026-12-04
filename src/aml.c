#include "aml.h"

#include <libc\string.h>

/*
 * AML PkgLength:
 *
 * Bits 7-6 of the first byte specify how many
 * additional bytes are used (0 through 3).
 *
 * The encoded length includes the bytes occupied
 * by the PkgLength itself.
 */
bool aml_read_pkg_length(
    aml_reader_t *reader,
    uint32_t *length
) {
    if (reader == NULL || length == NULL)
        return false;

    uint8_t lead;

    if (!aml_peek_u8(reader, &lead))
        return false;

    uint8_t follow = lead >> 6;

    if (aml_remaining(reader) < (size_t)follow + 1)
        return false;

    aml_read_u8(reader, &lead);

    uint32_t result = follow
        ? (lead & 0x0F)
        : (lead & 0x3F);

    for (uint8_t i = 0; i < follow; i++) {
        uint8_t byte;
        aml_read_u8(reader, &byte);

        result |= (uint32_t)byte << (4 + i * 8);
    }

    *length = result;
    return true;
}

static bool aml_name_char(
    uint8_t c,
    bool first
) {
    if (c == '_')
        return true;

    if (c >= 'A' && c <= 'Z')
        return true;

    if (!first && c >= '0' && c <= '9')
        return true;

    return false;
}

bool aml_read_name(
    aml_reader_t *reader,
    aml_name_t *name
) {
    if (reader == NULL || name == NULL)
        return false;

    size_t start = reader->position;
    memset(name, 0, sizeof(*name));

    uint8_t c;

    if (!aml_peek_u8(reader, &c))
        return false;

    if (c == 0x5C) {
        name->rooted = true;
        aml_skip(reader, 1);
    } else {
        while (aml_peek_u8(reader, &c) &&
               c == 0x5E) {
            if (name->parent_count == UINT8_MAX)
                goto fail;

            name->parent_count++;
            aml_skip(reader, 1);
        }
    }

    if (!aml_peek_u8(reader, &c))
        goto fail;

    uint8_t count = 1;

    if (c == 0x00) {
        aml_skip(reader, 1);
        return true;
    }

    if (c == 0x2E) {
        count = 2;
        aml_skip(reader, 1);
    } else if (c == 0x2F) {
        aml_skip(reader, 1);

        if (!aml_read_u8(reader, &count))
            goto fail;

        if (count == 0)
            goto fail;
    }

    if (aml_remaining(reader) < (size_t)count * 4)
        goto fail;

    for (uint16_t i = 0; i < count; i++) {
        for (uint8_t j = 0; j < 4; j++) {
            uint8_t ch;

            if (!aml_read_u8(reader, &ch))
                goto fail;

            if (!aml_name_char(ch, j == 0))
                goto fail;

            name->segments[i][j] = (char)ch;
        }

        name->segments[i][4] = '\0';
    }

    name->segment_count = count;
    return true;

fail:
    reader->position = start;
    return false;
}



bool aml_reader_init(
    aml_reader_t *reader,
    const uint8_t *data,
    size_t length
) {
    if (reader == NULL || data == NULL)
        return false;

    reader->data = data;
    reader->length = length;
    reader->position = 0;

    return true;
}

size_t aml_remaining(
    const aml_reader_t *reader
) {
    if (reader == NULL ||
        reader->position > reader->length)
        return 0;

    return reader->length - reader->position;
}

bool aml_read_u8(
    aml_reader_t *reader,
    uint8_t *value
) {
    if (reader == NULL ||
        value == NULL ||
        aml_remaining(reader) < 1)
        return false;

    *value = reader->data[reader->position++];
    return true;
}

bool aml_peek_u8(
    const aml_reader_t *reader,
    uint8_t *value
) {
    if (reader == NULL ||
        value == NULL ||
        aml_remaining(reader) < 1)
        return false;

    *value = reader->data[reader->position];
    return true;
}

bool aml_skip(
    aml_reader_t *reader,
    size_t count
) {
    if (reader == NULL ||
        count > aml_remaining(reader))
        return false;

    reader->position += count;
    return true;
}

/*
 * AML multi-byte integer values use
 * little-endian byte ordering.
 */
static bool aml_read_integer(
    aml_reader_t *reader,
    uint64_t *value,
    size_t bytes
) {
    if (reader == NULL ||
        value == NULL ||
        bytes == 0 ||
        bytes > 8 ||
        aml_remaining(reader) < bytes)
        return false;

    uint64_t result = 0;

    for (size_t i = 0; i < bytes; i++) {
        result |=
            (uint64_t)reader->data[reader->position + i]
            << (i * 8);
    }

    reader->position += bytes;
    *value = result;

    return true;
}

bool aml_read_u16(
    aml_reader_t *reader,
    uint16_t *value
) {
    if (value == NULL)
        return false;

    uint64_t result;

    if (!aml_read_integer(reader, &result, 2))
        return false;

    *value = (uint16_t)result;
    return true;
}

bool aml_read_u32(
    aml_reader_t *reader,
    uint32_t *value
) {
    if (value == NULL)
        return false;

    uint64_t result;

    if (!aml_read_integer(reader, &result, 4))
        return false;

    *value = (uint32_t)result;
    return true;
}

bool aml_read_u64(
    aml_reader_t *reader,
    uint64_t *value
) {
    return aml_read_integer(reader, value, 8);
}
