void calculateEnchantmentRNG(struct SeedHolder *seedHolder, struct Trade *trade);

int findByteSequence(unsigned char *buffer, int bufferLen, unsigned char *key, int keyLen) {
    for (int i = 0; i<bufferLen; ++i) {
        if (buffer[i] == key[0]) {
            for (int j = 1; j<keyLen; ++j) {
                if (buffer[i+j] != key[j]) {
                    break;
                }
                else if (j+1 == keyLen) {
                    return i;
                }
            }
        }
    }
    return -1;
}

bool findNextTrade(struct SeedHolder *seedHolder, struct Trade *trade) {
    int firstTrade = nextInt(seedHolder, 3);
    switch (firstTrade) {
        case 0: {
            int secondTrade = nextInt(seedHolder, 2);
            if (secondTrade == 0) {
                calculateEnchantmentRNG(seedHolder, trade);
                return true;
            }
        }
        break;
        case 1:{
            calculateEnchantmentRNG(seedHolder, trade);
            int secondTrade = nextInt(seedHolder, 2);
            return true;
        }
        break;
        case 2:{
            int secondTrade = nextInt(seedHolder, 2);
            if (secondTrade == 1) {
                calculateEnchantmentRNG(seedHolder, trade);
                return true;
            }
        }
        break;
    }
    
    return false;
}

void calculateEnchantmentRNG(struct SeedHolder *seedHolder, struct Trade *trade) {
    trade->rolledEnch = nextInt(seedHolder, 40);
    trade->rolledLevel = 1;
    if (enchantments[trade->rolledEnch].maxLvl != 1) {
        trade->rolledLevel = nextInt(seedHolder, enchantments[trade->rolledEnch].maxLvl) + 1;
    }
    trade->rolledPrice = 2 + nextInt(seedHolder, 5 + trade->rolledLevel * 10) + 3 * trade->rolledLevel;
    if (enchantments[trade->rolledEnch].doublePrice) trade->rolledPrice *= 2;
    if (trade->rolledPrice > 64) trade->rolledPrice = 64;
}