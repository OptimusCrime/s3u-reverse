// application.h with SDL 3: the application's own folder and the dialog to choose one.

#include "platform/application.h"

#include <SDL3/SDL.h>

#include <string>

namespace s3re::platform {

namespace {

struct Choice {
    bool done = false;
    std::string folder;
};

void SDLCALL Chosen(void* choice, const char* const* folders, int /*filter*/) {
    auto* const result = static_cast<Choice*>(choice);
    if (folders == nullptr) {
        SDL_Log("no folder dialog: %s", SDL_GetError());
    } else if (*folders != nullptr) {
        result->folder = *folders;
    }
    result->done = true;
}

}  // namespace

std::string ApplicationData() {
    char* const folder = SDL_GetPrefPath(nullptr, "Settlers 3");  // (makes it, too)
    const std::string text = folder == nullptr ? "" : folder;
    SDL_free(folder);
    return text;
}

std::string ChooseFolder(const std::string& title) {
    if (!SDL_InitSubSystem(SDL_INIT_VIDEO)) {
        return "";
    }
    Choice choice;
    const SDL_PropertiesID wishes = SDL_CreateProperties();
    SDL_SetStringProperty(wishes, SDL_PROP_FILE_DIALOG_TITLE_STRING, title.c_str());
    SDL_ShowFileDialogWithProperties(SDL_FILEDIALOG_OPENFOLDER, &Chosen, &choice, wishes);
    while (!choice.done) {
        SDL_PumpEvents();
        SDL_Delay(10);
    }
    SDL_DestroyProperties(wishes);
    SDL_QuitSubSystem(SDL_INIT_VIDEO);
    return choice.folder;
}

}  // namespace s3re::platform
