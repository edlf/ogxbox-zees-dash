#include "transfer_queue.h"
#include "path_utils.h"
#include "setting_labels.h"
#include "translation.h"

enum QueueItem
{
    QUEUE_TRANSFER,
    QUEUE_CLEAR,
    QUEUE_FIRST_TRANSFER
};

void TransferQueue::Add(const QueuedTransfer &transfer)
{
    for (size_t i = 0; i < m_items.size(); i++)
    {
        if (m_items[i].source == transfer.source && m_items[i].target == transfer.target)
        {
            return;
        }
    }
    m_items.push_back(transfer);
}

bool TransferQueue::Run()
{
    int item = QUEUE_TRANSFER;
    while (item >= 0 && !m_items.empty())
    {
        SettingLabels labels;
        labels.Add("Transfer it now");
        labels.Add("Clear it");
        for (size_t i = 0; i < m_items.size(); i++)
        {
            const std::string name = m_items[i].is_upload ? FileNameOf(m_items[i].source) : FtpFileName(m_items[i].source);
            labels.Add((m_items[i].is_upload ? Translated("Up: ") : Translated("Down: ")) + name);
        }
        item = labels.Run(m_menus, L"Queue", item, MENU_FOOTER_SUBMENU);
        if (item == QUEUE_TRANSFER)
        {
            return true;
        }
        if (item == QUEUE_CLEAR)
        {
            m_items.clear();
        }
        else if (item >= QUEUE_FIRST_TRANSFER)
        {
            AskToRemove(item - QUEUE_FIRST_TRANSFER);
        }
    }
    return false;
}

void TransferQueue::AskToRemove(size_t index)
{
    const QueuedTransfer &transfer = m_items[index];
    if (m_dialogs.Ask("Queue", Say("From %1\nTo %2", ShownPath(transfer.source), ShownPath(transfer.target)), "Remove"))
    {
        m_items.erase(m_items.begin() + index);
    }
}
