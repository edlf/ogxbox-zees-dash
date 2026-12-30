#include "path_utils.h"
#include "text_utils.h"
#include <ctype.h>
#include <string.h>
#include <vector>

static bool is_letter(char c)
{
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
}

static const char USB_NAME[] = "usb";
static const char SECOND_DISK_NAME[] = "hdd1-";
static const int SECOND_DISK_DRIVE_COUNT = sizeof(SECOND_DISK_PARTITIONS) - 1;

static char to_upper(char c)
{
    return (c >= 'a' && c <= 'z') ? (char)(c - 'a' + 'A') : c;
}

static bool is_usb_letter(char letter)
{
    const char upper = to_upper(letter);
    return upper >= FIRST_USB_LETTER && upper < FIRST_USB_LETTER + USB_DRIVE_COUNT;
}

bool IsUsbPath(const std::string &path)
{
    return IsAbsolutePath(path) && is_usb_letter(path[0]);
}

bool IsSecondDiskLetter(char letter)
{
    return letter >= FIRST_SECOND_DISK_LETTER && letter < FIRST_SECOND_DISK_LETTER + SECOND_DISK_DRIVE_COUNT;
}

std::string DriveName(char letter)
{
    if (is_usb_letter(letter))
    {
        return USB_NAME + std::string(1, (char)('0' + to_upper(letter) - FIRST_USB_LETTER));
    }
    if (IsSecondDiskLetter(letter))
    {
        return SECOND_DISK_NAME + std::string(1, SECOND_DISK_PARTITIONS[letter - FIRST_SECOND_DISK_LETTER]);
    }
    return std::string(1, to_upper(letter));
}

std::string ShownPath(const std::string &path)
{
    return IsAbsolutePath(path) && (is_usb_letter(path[0]) || IsSecondDiskLetter(path[0])) ? DriveName(path[0]) + path.substr(1) : path;
}

// The letter of a drive with a longer name, 0 if it isn't one's
static char letter_of_name(const std::string &name)
{
    for (int i = 0; i < USB_DRIVE_COUNT; i++)
    {
        if (EqualsIgnoreCase(name, DriveName((char)(FIRST_USB_LETTER + i))))
        {
            return (char)(FIRST_USB_LETTER + i);
        }
    }
    for (int i = 0; i < SECOND_DISK_DRIVE_COUNT; i++)
    {
        if (EqualsIgnoreCase(name, DriveName((char)(FIRST_SECOND_DISK_LETTER + i))))
        {
            return (char)(FIRST_SECOND_DISK_LETTER + i);
        }
    }
    return 0;
}

std::string ConfigPath(const std::string &path)
{
    return ReplaceAll(ShownPath(path), "\\", "/");
}

std::string NormalizePath(const std::string &original)
{
    // Without the colon it's just a name
    const size_t colon = original.find(':');
    const char letter = (colon == std::string::npos) ? 0 : letter_of_name(original.substr(0, colon));
    const std::string path = (letter != 0) ? letter + original.substr(colon) : original;
    std::string normal;
    for (size_t i = 0; i < path.size(); i++)
    {
        const char c = (path[i] == '/') ? '\\' : path[i];
        const bool repeated = (c == '\\' && !normal.empty() && normal[normal.size() - 1] == '\\');
        if (!repeated)
        {
            normal += c;
        }
    }
    if (normal.size() == 2 && normal[1] == ':')
    {
        normal += '\\';
    }
    if (normal.size() > 3 && normal[normal.size() - 1] == '\\')
    {
        normal.erase(normal.size() - 1);
    }
    return normal;
}

std::string JoinPath(const std::string &folder, const std::string &name)
{
    if (folder.empty())
    {
        return name;
    }
    return (folder[folder.size() - 1] == '\\') ? folder + name : folder + "\\" + name;
}

std::string ParentPath(const std::string &path)
{
    if (path.empty() || IsDriveRoot(path))
    {
        return "";
    }
    const size_t slash = path.rfind('\\');
    if (slash == std::string::npos)
    {
        return "";
    }
    // The backslash of a drive stays
    return (slash == 2 && path[1] == ':') ? path.substr(0, 3) : path.substr(0, slash);
}

std::string FileNameOf(const std::string &path)
{
    const size_t slash = path.rfind('\\');
    return (slash == std::string::npos) ? path : path.substr(slash + 1);
}

std::string ExtensionOf(const std::string &path)
{
    const std::string name = FileNameOf(path);
    const size_t dot = name.rfind('.');
    return (dot == std::string::npos) ? "" : ToLower(name.substr(dot + 1));
}

bool IsDriveRoot(const std::string &path)
{
    return IsAbsolutePath(path) && path.size() <= 3;
}

char ParseDrive(const std::string &text)
{
    const std::string name = Trim(text);
    const std::string path = NormalizePath(name.find(':') == std::string::npos ? name + ":" : name);
    return (IsAbsolutePath(path) && IsDriveRoot(path)) ? (char)toupper((unsigned char)path[0]) : 0;
}

bool IsAbsolutePath(const std::string &path)
{
    return path.size() >= 2 && (is_letter(path[0]) || IsSecondDiskLetter(path[0])) && path[1] == ':' && (path.size() == 2 || path[2] == '\\');
}

bool IsSameOrInside(const std::string &path, const std::string &folder)
{
    if (folder.empty() || path.size() < folder.size() || !EqualsIgnoreCase(path.substr(0, folder.size()), folder))
    {
        return false;
    }
    return path.size() == folder.size() || folder[folder.size() - 1] == '\\' || path[folder.size()] == '\\';
}

static bool is_fatx_character(char character)
{
    const unsigned char c = (unsigned char)character;
    return c >= 0x20 && c < 0x7F && strchr("\"*+,/:;<=>?\\|", c) == NULL;
}

bool IsValidFatxName(const std::string &name)
{
    if (name.empty() || name.size() > FATX_NAME_MAX || name == "." || name == "..")
    {
        return false;
    }
    for (size_t i = 0; i < name.size(); i++)
    {
        if (!is_fatx_character(name[i]))
        {
            return false;
        }
    }
    return true;
}

static void add_ftp_part(std::vector<std::string> &parts, const std::string &part)
{
    if (part == "..")
    {
        if (!parts.empty())
        {
            parts.pop_back();
        }
    }
    else if (!part.empty() && part != ".")
    {
        parts.push_back(part);
    }
}

std::string ResolveFtpPath(const std::string &current, const std::string &argument)
{
    const bool absolute = !argument.empty() && (argument[0] == '/' || argument[0] == '\\');
    const std::string whole = absolute ? argument : current + "/" + argument;

    std::vector<std::string> parts;
    std::string part;
    for (size_t i = 0; i < whole.size(); i++)
    {
        if (whole[i] == '/' || whole[i] == '\\')
        {
            add_ftp_part(parts, part);
            part.erase();
        }
        else
        {
            part += whole[i];
        }
    }
    add_ftp_part(parts, part);

    std::string resolved;
    for (size_t i = 0; i < parts.size(); i++)
    {
        resolved += "/" + parts[i];
    }
    return resolved.empty() ? "/" : resolved;
}

std::string FtpToXboxPath(const std::string &ftp_path)
{
    if (ftp_path.size() < 2 || ftp_path[0] != '/')
    {
        return "";
    }
    const size_t slash = ftp_path.find('/', 1);
    const std::string rest = (slash == std::string::npos) ? "" : ftp_path.substr(slash);
    std::string name = ftp_path.substr(1, (slash == std::string::npos) ? std::string::npos : slash - 1);
    // "/E:/Games" works as well as "/E/Games"
    if (name.size() > 1 && name[name.size() - 1] == ':')
    {
        name.erase(name.size() - 1);
    }
    // A USB drive's letter isn't one of its names
    const bool is_plain = name.size() == 1 && is_letter(name[0]) && !is_usb_letter(name[0]);
    const char letter = is_plain ? name[0] : letter_of_name(name);
    return (letter == 0) ? "" : NormalizePath(std::string(1, letter) + ":\\" + rest);
}
