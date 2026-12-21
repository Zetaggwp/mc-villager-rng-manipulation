void InitEnchantmentsListViewState(struct FilteredListViewState *enchantmentsListViewState);
bool FilterEnchantmentsList(struct FilteredListViewState *enchantmentsListViewState);
void EnchantmentsListResult(struct FilteredListViewState *enchantmentsListViewState);

struct FilteredListViewState enchantmentsListViewState;
int enchantmentsPreviousFilterMatches = 0;
char enchantmentsInputTextLowered[30];
char enchantmentsListTextLowered[96];

void InitEnchantmentsListViewState(struct FilteredListViewState *enchantmentsListViewState) {
    int textX = GetScreenWidth()/2-MeasureText("Insert Observed Trade", 20);
    enchantmentsListViewState->listViewBounds = (Rectangle){textX,GetScreenHeight()/2,160,128};
    enchantmentsListViewState->listSize = Mending+1; // Mending is Last Enchant
    enchantmentsListViewState->filterMatches = 0;
    
    enchantmentsListViewState->listScrollIndex = 0;
    enchantmentsListViewState->listActive = -1;
    enchantmentsListViewState->listFocus = -1;
    enchantmentsListViewState->filteredListScrollIndex = 0;
    enchantmentsListViewState->filteredListActive = -1;
    enchantmentsListViewState->filteredListFocus = -1;
    
    enchantmentsListViewState->editing = false;
    enchantmentsListViewState->textBoxBounds = (Rectangle){textX,GetScreenHeight()/2-32,160,32};
    enchantmentsListViewState->textSize = 96;
    enchantmentsListViewState->inputTextSize = 30;
    
    enchantmentsListViewState->filterFunction = FilterEnchantmentsList;
    enchantmentsListViewState->resultFunction = EnchantmentsListResult;
    
    enchantmentsListViewState->list = MemAlloc(sizeof(char *) * enchantmentsListViewState->listSize);
    enchantmentsListViewState->text = MemAlloc(sizeof(char *) * enchantmentsListViewState->textSize);
    enchantmentsListViewState->inputText = MemAlloc(sizeof(char *) * enchantmentsListViewState->inputTextSize);
    
    for (int i = 0; i<enchantmentsListViewState->listSize; ++i) {
        enchantmentsListViewState->list[i] = enchantments[i].name;
    }
    TextCopy(enchantmentsListViewState->text, enchantments[0].name);
}

bool FilterEnchantmentsList(struct FilteredListViewState *enchantmentsListViewState) {
    enchantmentsListViewState->filterMatches = 0;
    if (TextLength(enchantmentsListViewState->inputText) != 0) {
        TextCopy(enchantmentsInputTextLowered, TextToLower(enchantmentsListViewState->inputText));
        for (int i = 0; i<enchantmentsListViewState->listSize; ++i) {
            TextCopy(enchantmentsListTextLowered, TextToLower(enchantments[i].name));
            if (TextFindIndex(enchantmentsListTextLowered, enchantmentsInputTextLowered) >= 0) {
                ++enchantmentsListViewState->filterMatches;
            }
        }
    }
    
    if (enchantmentsListViewState->filterMatches != enchantmentsPreviousFilterMatches) {
        enchantmentsListViewState->filteredListActive = -1;
        enchantmentsListViewState->filteredListFocus = -1;
        enchantmentsListViewState->filteredListScrollIndex = 0;
    }
    
    if (enchantmentsListViewState->filterMatches == 0) return false;
    
    if (enchantmentsListViewState->filteredList) {
        MemFree(enchantmentsListViewState->filteredList);
        enchantmentsListViewState->filteredList = NULL;
    }
    
    enchantmentsListViewState->filteredList = MemAlloc(sizeof(char *) * enchantmentsListViewState->filterMatches);
    
    enchantmentsListViewState->listActive = -1;
    enchantmentsListViewState->listFocus = -1;
    enchantmentsListViewState->listScrollIndex = 0;
    
    int added = 0;
    
    for (int i = 0; i<enchantmentsListViewState->listSize; ++i) {
        TextCopy(enchantmentsListTextLowered, TextToLower(enchantments[i].name));
        if (TextFindIndex(enchantmentsListTextLowered, enchantmentsInputTextLowered) >= 0) {
            enchantmentsListViewState->filteredList[added++] = enchantments[i].name;
        }
    }
    
    enchantmentsPreviousFilterMatches = enchantmentsListViewState->filterMatches;
    return true;
}

void EnchantmentsListResult(struct FilteredListViewState *enchantmentsListViewState) {
    if (enchantmentsListViewState->listActive != -1) {
        selectedEnchant = enchantmentsListViewState->listActive;
    }
    else if (enchantmentsListViewState->filteredListActive != -1) {
        for (int i = 0; i<enchantmentsListViewState->listSize; ++i) {
            if (TextIsEqual(enchantments[i].name, enchantmentsListViewState->filteredList[enchantmentsListViewState->filteredListActive])) {
                selectedEnchant = i;
                break;
            }
        }
        
    }
}