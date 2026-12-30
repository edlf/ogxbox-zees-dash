#ifndef FILE_TASK_RUNNER_H_
#define FILE_TASK_RUNNER_H_

#include "dialog_presenter.h"
#include "skipping_task.h"
#include <string>

// Runs it with its progress. Warns before names the hard disk can't store are
// changed; the task is cancelled if they shouldn't be.
void RunFileTask(DialogPresenter &dialogs, FileTask &task, const std::string &title);

// Also lets what fails be skipped, and tells what was
void RunSkippingTask(DialogPresenter &dialogs, SkippingTask &task, const std::string &title);

#endif // FILE_TASK_RUNNER_H_
