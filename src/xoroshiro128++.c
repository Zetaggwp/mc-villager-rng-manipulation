#include<stdint.h>
#include<assert.h>


struct seed {
    union {
        int64_t seedVal;
        int8_t seedArr[8];
    } data;
};

struct SeedHolder {
    struct seed seedLo;
    struct seed seedHi;
};

int32_t nextInt(struct SeedHolder *seedHolder, int32_t bound);
int64_t nextLong(struct SeedHolder *seedHolder);
uint64_t rotl(const uint64_t value, int32_t shift);

int32_t nextInt(struct SeedHolder *seedHolder, int32_t bound) {
    assert(bound > 0);
    uint64_t constant = 4294967295L;
    
    uint64_t randomBits = (uint64_t)((uint32_t)nextLong(seedHolder));
    uint64_t multipliedRandomBits = randomBits * bound;
    uint64_t fractionalPart = multipliedRandomBits & constant;
    if (fractionalPart < bound) {
        for (int32_t unbiasedBucketsStartIndex = (~bound + 1) % bound;
            fractionalPart < unbiasedBucketsStartIndex;
            fractionalPart = multipliedRandomBits & constant
			) {
            randomBits = (uint64_t)((uint32_t)nextLong(seedHolder));
            multipliedRandomBits = randomBits * bound;            
        }
    }
    
    uint64_t integerPart = multipliedRandomBits >> 32;
    return (uint32_t)integerPart;
}

int64_t nextLong(struct SeedHolder *seedHolder) {
    int64_t s0 = seedHolder->seedLo.data.seedVal;
    int64_t s1 = seedHolder->seedHi.data.seedVal;
    int64_t result = rotl(s0 + s1, 17) + s0;
    s1 ^= s0;
    seedHolder->seedLo.data.seedVal = rotl(s0, 49) ^ s1 ^ s1 << 21;
    seedHolder->seedHi.data.seedVal = rotl(s1, 28);
    return result;
}

uint64_t rotl(const uint64_t value, int32_t shift) {
    if ((shift &= sizeof(value)*8 - 1) == 0)
    return value;
    return (value << shift) | (value >> (sizeof(value)*8 - shift));
}