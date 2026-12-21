// GUI_FILTERED_LISTVIEW Component By Zetaggwp

struct FilteredListViewState {
    Rectangle listViewBounds;
    char **list; 
    int listSize;
    char **filteredList;
    int filterMatches; // Will be used as filteredListSize
    int listScrollIndex;
    int listActive;
    int listFocus;
    int filteredListScrollIndex;
    int filteredListActive;
    int filteredListFocus;
    
    bool editing;
    Rectangle textBoxBounds;
    char *text;
    int textSize;
    char *inputText;
    int inputTextSize;
    
    bool (*filterFunction)(struct FilteredListViewState *); // Function is expected to return false if NO element matches the filter (the original list will be used instead)
    void (*resultFunction)(struct FilteredListViewState *);
};

void GuiFilteredListView(struct FilteredListViewState *state);

#ifdef GUI_FILTERED_LISTVIEW_IMPLEMENTATION
    void GuiFilteredListView(struct FilteredListViewState *state) {
        if (state->editing) {
            
            #if defined(PLATFORM_WEB)
                float mouseWheel = GetMouseWheelMove();
                state->listScrollIndex -= mouseWheel;
                if (state->listScrollIndex > state->listSize - state->listViewBounds.height/32) state->listScrollIndex = state->listSize - state->listViewBounds.height/32;
                state->filteredListScrollIndex -= mouseWheel;
                if (state->filteredListScrollIndex > state->filterMatches - state->listViewBounds.height/32) state->filteredListScrollIndex = state->filterMatches - state->listViewBounds.height/32;
            #endif
            
            if (state->filterFunction != NULL && state->filterFunction(state)) {
                if (GuiListViewEx(state->listViewBounds, state->filteredList, state->filterMatches, &state->filteredListScrollIndex, &state->filteredListActive, &state->filteredListFocus)) {
                    TextCopy(state->text, state->filteredList[state->filteredListActive]);
                }
            }
            else {            
                if (GuiListViewEx(state->listViewBounds, state->list, state->listSize, &state->listScrollIndex, &state->listActive, &state->listFocus)) {
                    TextCopy(state->text, state->list[state->listActive]);
                }
            }
            
            if (state->resultFunction != NULL) {
                state->resultFunction(state);
            }
        }
        
        if (!state->editing) {
            if (GuiTextBox(state->textBoxBounds, state->text, state->textSize, state->editing)) {
                state->editing = !state->editing;
                memset(state->inputText,0,state->textSize);
                state->listActive = -1;
                state->listFocus = -1;
                state->listScrollIndex = 0;
            }
        }
        else {
            if (GuiTextBox(state->textBoxBounds, state->inputText, state->inputTextSize, state->editing)) {
                state->editing = !state->editing;
            }
        }
    }
#endif

