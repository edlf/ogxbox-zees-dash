#ifndef ACTION_RESULT_H_
#define ACTION_RESULT_H_

#include "dialog_presenter.h"
#include <string>

// How a menu item ended, for the batch it may be in
enum ActionResult
{
    RESULT_DONE,
    RESULT_FAILED,  // And the user was told
    RESULT_DECLINED // The user said no: the rest of a batch is skipped
};

// Tells what went wrong. Done if problem is empty.
ActionResult ReportProblem(DialogPresenter &dialogs, const std::string &problem);

#endif // ACTION_RESULT_H_
