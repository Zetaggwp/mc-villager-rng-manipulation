
enum EnchantmentId {
    Protection = 0,
    Fire_Protection,
    Feather_Falling,
    Blast_Protection,
    Projectile_Protection,
    Respiration,
    Aqua_Affinity,
    Thorns,
    Depth_Strider,
    Sharpness,
    Smite,
    Bane_of_Arthropods,
    Knockback,
    Fire_Aspect,
    Looting,
    Sweeping_Edge,
    Efficiency,
    Silk_Touch,
    Unbreaking,
    Fortune,
    Power,
    Punch,
    Flame,
    Infinity,
    Luck_of_the_Sea,
    Lure,
    Loyalty,
    Impaling,
    Riptide,
    Channeling,
    Multishot,
    Quick_Charge,
    Piercing,
    Density,
    Breach,
    Lunge,
    Curse_of_Binding,
    Curse_of_Vanishing,
    Frost_Walker,
    Mending
};

struct Enchantment {
    const char *name;
    int maxLvl;
    bool doublePrice;
};

struct Trade {
    int rolledEnch;
    int rolledLevel;
    int rolledPrice;
};

void calculateEnchantmentRNG(struct SeedHolder *seedHolder, struct Trade *trade);

struct Enchantment enchantments[] = {
    {"Protection", 4},
    {"Fire Protection", 4},
    {"Feather Falling", 4},
    {"Blast Protection", 4},
    {"Projectile Protection", 4},
    {"Respiration", 3},
    {"Aqua Affinity", 1},
    {"Thorns", 3},
    {"Depth Strider", 3},
    {"Sharpness", 5},
    {"Smite", 5},
    {"Bane of Arthropods", 5},
    {"Knockback", 2},
    {"Fire Aspect", 2},
    {"Looting", 3},
    {"Sweeping Edge", 3},
    {"Efficiency", 5},
    {"Silk Touch", 1},
    {"Unbreaking", 3},
    {"Fortune", 3},
    {"Power", 5},
    {"Punch", 2},
    {"Flame", 1},
    {"Infinity", 1},
    {"Luck of the Sea", 3},
    {"Lure", 3},
    {"Loyalty", 3},
    {"Impaling", 5},
    {"Riptide", 3},
    {"Channeling", 1},
    {"Multishot", 1},
    {"Quick Charge", 3},
    {"Piercing", 4},
    {"Density", 5},
    {"Breach", 4},
    {"Lunge", 3},
    {"Curse of Binding", 1, true},
    {"Curse of Vanishing", 1, true},
    {"Frost Walker", 2, true},
    {"Mending", 1, true},
};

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