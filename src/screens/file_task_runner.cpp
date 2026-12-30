#include "file_task_runner.h"
#include "text_utils.h"
#include "translation.h"

static const size_t SHOWN_NAME_MAX = 60;

static std::string shown_name(const std::string &name)
{
    return (name.size() > SHOWN_NAME_MAX) ? name.substr(0, SHOWN_NAME_MAX) + "..." : name;
}

static bool confirm_new_names(DialogPresenter &dialogs, const FileTask &task)
{
    const std::string count = FormatText("%d", task.NewNameCount());
    return dialogs.Ask("Names will be changed",
                       Say("The Xbox can't store %1 of the names: they are longer than 42 characters, or have accents, commas or +. "
                           "\"%2\" becomes \"%3\".",
                           count,
                           shown_name(task.OldName()),
                           task.NewName()),
                       "Continue");
}

void RunFileTask(DialogPresenter &dialogs, FileTask &task, const std::string &title)
{
    task.OfferNewNames();
    dialogs.RunProgress(task, title);
    if (!task.WaitsForAnswer())
    {
        return;
    }
    if (!confirm_new_names(dialogs, task))
    {
        task.Cancel();
        return;
    }
    task.AcceptNewNames();
    dialogs.RunProgress(task, title);
}

void RunSkippingTask(DialogPresenter &dialogs, SkippingTask &task, const std::string &title)
{
    task.OfferToSkip();
    RunFileTask(dialogs, task, title);
    if (!task.Skipped().IsEmpty())
    {
        dialogs.Tell("Skipped", task.Skipped().Describe());
    }
}
