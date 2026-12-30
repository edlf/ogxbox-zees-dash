#include "tv_menu.h"
#include "setting_labels.h"
#include "translation.h"

static const unsigned int WIDE_FLAGS = XC_VIDEO_FLAGS_WIDESCREEN | XC_VIDEO_FLAGS_LETTERBOX;

enum TvItem
{
    TV_STANDARD,
    TV_480P,
    TV_720P,
    TV_1080I,
    TV_SHAPE,
    TV_60HZ
};

static std::string describe_shape(unsigned int flags)
{
    return (flags & XC_VIDEO_FLAGS_WIDESCREEN) ? Translated("widescreen") : (flags & XC_VIDEO_FLAGS_LETTERBOX) ? Translated("letterbox") : Translated("normal");
}

static unsigned int next_shape(unsigned int flags)
{
    const unsigned int others = flags & ~WIDE_FLAGS;
    if (flags & XC_VIDEO_FLAGS_WIDESCREEN)
    {
        return others;
    }
    return others | ((flags & XC_VIDEO_FLAGS_LETTERBOX) ? XC_VIDEO_FLAGS_WIDESCREEN : XC_VIDEO_FLAGS_LETTERBOX);
}

static VideoStandard next_standard(VideoStandard standard)
{
    return (standard == STANDARD_PAL) ? STANDARD_NTSC_M : (VideoStandard)(standard + 1);
}

bool RunTvMenu(MenuRunner &menus, ConsoleVideo &video)
{
    int item = 0;
    while (item >= 0)
    {
        const bool has_60hz = video.standard == STANDARD_PAL;
        const bool has_hdtv = !has_60hz && XGetAVPack() == XC_AV_PACK_HDTV;
        SettingLabels labels;
        labels.Add(Say("TV: %1", DescribeVideoStandard(video.standard)));
        labels.AddSwitch("480p", (video.flags & XC_VIDEO_FLAGS_HDTV_480p) != 0, has_hdtv);
        labels.AddSwitch("720p", (video.flags & XC_VIDEO_FLAGS_HDTV_720p) != 0, has_hdtv);
        labels.AddSwitch("1080i", (video.flags & XC_VIDEO_FLAGS_HDTV_1080i) != 0, has_hdtv);
        labels.Add(Say("Picture: %1", describe_shape(video.flags)));
        labels.AddSwitch("PAL 60 Hz", (video.flags & XC_VIDEO_FLAGS_PAL_60Hz) != 0, has_60hz);
        item = labels.Run(menus, L"TV", item, MENU_FOOTER_SUBMENU);

        switch (item)
        {
        case TV_STANDARD:
            video.standard = next_standard(video.standard);
            break;
        case TV_480P:
            video.flags ^= XC_VIDEO_FLAGS_HDTV_480p;
            break;
        case TV_720P:
            video.flags ^= XC_VIDEO_FLAGS_HDTV_720p;
            break;
        case TV_1080I:
            video.flags ^= XC_VIDEO_FLAGS_HDTV_1080i;
            break;
        case TV_SHAPE:
            video.flags = next_shape(video.flags);
            break;
        case TV_60HZ:
            video.flags ^= XC_VIDEO_FLAGS_PAL_60Hz;
            break;
        default:
            break;
        }
    }
    return item != MENU_RESULT_CLOSE;
}
