#ifndef SAVE_LIBRARY_H_
#define SAVE_LIBRARY_H_

#include "progress_task.h"
#include <string>
#include <vector>

// Where saved games are: the hard disk or a memory unit
struct SaveLocation
{
    char letter;
    std::string name;

    bool IsHardDisk() const
    {
        return letter == 'E';
    }
    // In a sentence: "the hard disk", "memory unit 1A"
    std::string Phrase() const;
    std::string GamesFolder() const; // One folder per title
    // Downloads and other data of the titles. Empty on a memory unit.
    std::string DataFolder() const;
};

struct SavedItem
{
    std::string name;
    std::string folder;
    std::string picture; // May not exist
    FILETIME changed;    // Its newest file
    unsigned int blocks;
    bool is_download; // Not a save
    bool can_copy;    // Neither can what the game forbids
};

struct SavedGame
{
    std::string title_id; // The folder's name
    std::string name;
    std::string folder; // May not exist: only downloads
    std::string data_folder;
    std::string picture;
    unsigned int blocks; // Everything in both folders
    std::vector<SavedItem> items; // Newest first, then the downloads
};

// The blocks of a folder and everything in it, like the Xbox dashboard counts
// them. newest becomes the time of its newest file, if that's later.
unsigned int MeasureSaveFolder(const std::string &folder, FILETIME &newest);

// Reads every saved game of a location, sorted by name
class SaveScan : public ProgressTask
{
  public:
    explicit SaveScan(const SaveLocation &location);
    void Run();

    const std::vector<SavedGame> &Games() const
    {
        return m_games;
    }

  private:
    std::vector<std::string> ListTitles() const;
    SavedGame ReadGame(const std::string &title_id) const;
    static void ReadSaves(SavedGame &game, bool can_copy);
    static void ReadDownloads(SavedGame &game);

    SaveLocation m_location;
    std::vector<SavedGame> m_games;
};

#endif // SAVE_LIBRARY_H_
