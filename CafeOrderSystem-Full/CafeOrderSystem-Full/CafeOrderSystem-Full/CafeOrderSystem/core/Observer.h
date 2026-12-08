#pragma once
using namespace std;

class Observer;

// Observer pattern: Subject interface.
// The subject owns the state that changes and keeps the list of its observers.
class Subject
{
public:
    virtual ~Subject() = default;
    virtual void registerObserver(Observer* o) = 0;
    virtual void removeObserver(Observer* o) = 0;
    virtual void notifyObservers() = 0;
};

// Observer pattern: Observer interface.
// One update() method, which the subject calls when its state changes.
class Observer
{
public:
    virtual ~Observer() = default;
    virtual void update() = 0;
};
