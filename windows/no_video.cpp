#include "video.h"

// Instead of video.cpp: no video ever opens, and the dashboard says so

Video::Video() : m_reader(NULL), m_decoder(NULL), m_shown(-1), m_ended(false)
{
    memset(&m_size, 0, sizeof(m_size));
}

Video::~Video()
{
}

bool Video::Open(LPDIRECT3DDEVICE8, const VideoRequest &)
{
    return false;
}

void Video::Close()
{
}

void Video::Advance()
{
}

void Video::TogglePause()
{
}

void Video::Skip(int)
{
}
