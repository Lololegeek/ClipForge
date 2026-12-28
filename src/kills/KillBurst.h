#pragma once
#include <QList>
#include <optional>
namespace cf {
// Kills close to each other belong to the same clip: it is taken a moment after the last one.
class KillBurst {
  public:
    struct Rules {
        int minimum = 1; // kills needed to make a clip
        int before = 10; // seconds kept before the first kill
        int after = 6;   // seconds without a new kill before the clip is taken
        int longest = 60; // length of the replay: the first kill must still be in it
        int lag = 0;      // seconds a kill may take to be known: one more could already be on its way
    };
    struct Clip {
        double seconds;
        int kills;
    };
    void setRules(const Rules &rules) {
        rules_ = rules;
    }
    void add(qint64 at);
    void clear() {
        kills_.clear();
    }
    bool pending() const {
        return !kills_.isEmpty();
    }
    // The clip to take now, if it is time. The burst is then over, whether or not it had enough kills.
    std::optional<Clip> take(qint64 now);

  private:
    Rules rules_;
    QList<qint64> kills_;
};
} // namespace cf
