#include "action_result.h"

ActionResult ReportProblem(DialogPresenter &dialogs, const std::string &problem)
{
    if (problem.empty())
    {
        return RESULT_DONE;
    }
    dialogs.TellError(problem);
    return RESULT_FAILED;
}
