#include "menu_sounds.h"
#include "sound_blip.h"
#include "volume.h"
#include <vector>

static const int SAMPLES_PER_SECOND = 22050;

static LPDIRECTSOUNDBUFFER make_buffer(const BlipShape &shape)
{
    const std::vector<short> samples = MakeBlip(shape, SAMPLES_PER_SECOND);
    const DWORD size = (DWORD)(samples.size() * sizeof(short));
    WAVEFORMATEX format;
    memset(&format, 0, sizeof(format));
    format.wFormatTag = WAVE_FORMAT_PCM;
    format.nChannels = 1;
    format.nSamplesPerSec = SAMPLES_PER_SECOND;
    format.wBitsPerSample = 16;
    format.nBlockAlign = sizeof(short);
    format.nAvgBytesPerSec = SAMPLES_PER_SECOND * sizeof(short);
    DSBUFFERDESC description;
    memset(&description, 0, sizeof(description));
    description.dwSize = sizeof(description);
    description.dwBufferBytes = size;
    description.lpwfxFormat = &format;

    LPDIRECTSOUNDBUFFER buffer = NULL;
    void *data = NULL;
    DWORD locked = 0;
    if (FAILED(DirectSoundCreateBuffer(&description, &buffer)))
    {
        return NULL;
    }
    if (SUCCEEDED(buffer->Lock(0, size, &data, &locked, NULL, NULL, 0)))
    {
        memcpy(data, &samples[0], min(size, locked));
    }
    return buffer;
}

MenuSounds::MenuSounds() : m_volume(0), m_sound(NULL)
{
    memset(m_buffers, 0, sizeof(m_buffers));
}

MenuSounds::~MenuSounds()
{
    for (int i = 0; i < SOUND_COUNT; i++)
    {
        if (m_buffers[i] != NULL)
        {
            m_buffers[i]->Release();
        }
    }
    if (m_sound != NULL)
    {
        m_sound->Release();
    }
}

void MenuSounds::Create()
{
    static const BlipShape shapes[SOUND_COUNT] = {{1100.0, 1000.0, 35, 0.30}, {900.0, 1500.0, 80, 0.35}, {900.0, 550.0, 80, 0.35}};
    if (FAILED(DirectSoundCreate(NULL, &m_sound, NULL)))
    {
        m_sound = NULL;
        return;
    }
    for (int i = 0; i < SOUND_COUNT; i++)
    {
        m_buffers[i] = make_buffer(shapes[i]);
    }
}

void MenuSounds::SetVolume(int percent)
{
    if (percent == m_volume)
    {
        return;
    }
    m_volume = percent;
    if (m_sound == NULL)
    {
        Create();
    }
    for (int i = 0; i < SOUND_COUNT; i++)
    {
        if (m_buffers[i] != NULL)
        {
            m_buffers[i]->SetVolume(VolumeLevel(percent));
        }
    }
}

void MenuSounds::Play(Sound sound)
{
    if (m_volume > 0 && m_buffers[sound] != NULL)
    {
        DirectSoundDoWork();
        m_buffers[sound]->SetCurrentPosition(0);
        m_buffers[sound]->Play(0, 0, 0);
    }
}

void MenuSounds::PlayExample()
{
    Play(SOUND_SELECT);
}

void MenuSounds::OnPress(int digital_buttons, int analog_button)
{
    if (analog_button == XINPUT_GAMEPAD_B || (digital_buttons & XINPUT_GAMEPAD_BACK) != 0)
    {
        Play(SOUND_BACK);
    }
    else if (analog_button >= 0 || (digital_buttons & XINPUT_GAMEPAD_START) != 0)
    {
        Play(SOUND_SELECT);
    }
    else
    {
        Play(SOUND_MOVE);
    }
}
