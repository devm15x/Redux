#ifndef REDUX_AML_S5_H
#define REDUX_AML_S5_H
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
/* Recognizes common static Name(_S5_, Package(...)) definitions.
   Not a general AML interpreter. */
bool aml_find_s5(const uint8_t *aml, size_t length, uint8_t *a, uint8_t *b);
#endif
