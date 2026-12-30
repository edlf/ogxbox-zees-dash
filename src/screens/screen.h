#ifndef SCREEN_H_
#define SCREEN_H_

// A full screen, also drawn behind the panels open over it
class Screen
{
  public:
    virtual ~Screen()
    {
    }
    // Inside BeginFrame()/EndFrame()
    virtual void Draw() = 0;
};

#endif // SCREEN_H_
