#ifndef GAME_MEDIA_H_
#define GAME_MEDIA_H_

#include "dialog_presenter.h"
#include <string>

struct GameMediaRequest
{
    std::string server; // The address of a folder with <title ID>.png and .xmv files
    unsigned int title_id;
    std::string game_folder;
};

// Downloads a game's picture and video to where the menu finds them. Tells how
// it went. Old ones are kept as .bak.
void DownloadGameMedia(DialogPresenter &dialogs, const GameMediaRequest &request);

#endif // GAME_MEDIA_H_
