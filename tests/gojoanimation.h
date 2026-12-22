#ifndef GOJOANIMATION_H
#define GOJOANIMATION_H

class GojoAnimation
{
public:
    enum Frame { Idle, Jump1, Jump2, Jump3, Kneel, Punch1, Punch2, Punch3, FrameCount };
    enum State { Standing, JumpPrep, Airborne, Landing, CrouchEnter, Crouched, CrouchExit, Punching };

    void reset();
    void jump();
    void punch();
    void setCrouch(bool down);
    void step(double dt);
    Frame frame() const;
    State state() const { return current; }
    double height() const { return y; }

private:
    void enter(State next);
    State current = Standing;
    double elapsed = 0.0;
    double y = 0.0;
    double velocity = 0.0;
    bool crouchHeld = false;
};

#endif
