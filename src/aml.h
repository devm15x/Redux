#ifndef REDUX_AML_H
#define REDUX_AML_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>


typedef struct {
    const uint8_t *data;
    size_t length;
    size_t position;
} aml_reader_t;

bool aml_reader_init(
    aml_reader_t *reader,
    const uint8_t *data,
    size_t length
);

bool aml_read_u8(
    aml_reader_t *reader,
    uint8_t *value
);

bool aml_read_u16(
    aml_reader_t *reader,
    uint16_t *value
);

bool aml_read_u32(
    aml_reader_t *reader,
    uint32_t *value
);

bool aml_read_u64(
    aml_reader_t *reader,
    uint64_t *value
);

bool aml_peek_u8(
    const aml_reader_t *reader,
    uint8_t *value
);

bool aml_skip(
    aml_reader_t *reader,
    size_t count
);

size_t aml_remaining(
    const aml_reader_t *reader
);


#define AML_MAX_NAME_SEGMENTS 255

typedef struct {
    bool rooted;
    uint8_t parent_count;
    uint8_t segment_count;
    char segments[AML_MAX_NAME_SEGMENTS][5];
} aml_name_t;

bool aml_read_pkg_length(
    aml_reader_t *reader,
    uint32_t *length
);

bool aml_read_name(
    aml_reader_t *reader,
    aml_name_t *name
);


#endif
