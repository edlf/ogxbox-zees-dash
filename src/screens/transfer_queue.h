#ifndef TRANSFER_QUEUE_H_
#define TRANSFER_QUEUE_H_

#include "dialog_presenter.h"
#include "ftp_transfer.h"
#include "menu_runner.h"

// What is to be transferred
class TransferQueue
{
  public:
    TransferQueue(DialogPresenter &dialogs, MenuRunner &menus) : m_dialogs(dialogs), m_menus(menus)
    {
    }
    // Once, however often it's added
    void Add(const QueuedTransfer &transfer);
    void Set(const std::vector<QueuedTransfer> &items)
    {
        m_items = items;
    }
    const std::vector<QueuedTransfer> &Items() const
    {
        return m_items;
    }
    // Shows it, to change it. True if it's to be transferred now.
    bool Run();

  private:
    void AskToRemove(size_t index);

    DialogPresenter &m_dialogs;
    MenuRunner &m_menus;
    std::vector<QueuedTransfer> m_items;
};

#endif // TRANSFER_QUEUE_H_
