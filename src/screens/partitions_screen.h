#ifndef PARTITIONS_SCREEN_H_
#define PARTITIONS_SCREEN_H_

#include "disk_layout.h"
#include "drive_formatter.h"
#include "list_view.h"
#include "screen.h"
#include <string>

struct PartitionsParts
{
    ScreenTools tools;
    const Drives &drives;
    DriveFormatter &formatter;
};

// The hard disks' partition tables, as XBpartitioner shows them, and formatting
// what is in them
class PartitionsScreen : public Screen
{
  public:
    explicit PartitionsScreen(const PartitionsParts &parts);
    void Configure(const Layout *layout);

    void Run();
    void Draw();

  private:
    const DiskLayout &Disk() const
    {
        return m_disks[m_disk];
    }
    const DiskPartition &Selected() const
    {
        return Disk().partitions[m_list.Selected()];
    }
    bool HasSecondDisk() const
    {
        return !m_disks[1].partitions.empty();
    }
    // Stays on the same row
    void Read();
    void HandleButtons();
    void SwitchDisk();
    void Format();

    ListArea RowsArea() const;
    void DrawTable();
    // The partitions to scale
    void DrawMap(int top, int bottom);
    void DrawSelected(int top);
    std::string DescribeTable() const;

    Renderer &m_ui;
    GamepadInput &m_input;
    DialogPresenter &m_dialogs;
    const Drives &m_drives;
    DriveFormatter &m_formatter;
    const Layout *m_layout;

    DiskLayout m_disks[DISK_COUNT];
    int m_disk; // The shown one
    ListView m_list;
    bool m_open;
};

#endif // PARTITIONS_SCREEN_H_
