#pragma once

#include "domain/news2/News2Score.h"

#include <QtGlobal>

#include <optional>

class News2Assessment
{
public:
    struct Outcome
    {
        std::optional<std::pair<int, int>> scoreChange;
        std::optional<News2::ResponseLevel> raisedLevel;
        bool isAlarmCleared = false;
    };

    enum class MuteChange
    {
        Refused,
        Muted,
        Unmuted
    };

    Outcome assess(const News2::Inputs& inputs, qint64 now);
    MuteChange toggleMute(qint64 now);

    const News2::Snapshot& snapshot() const { return m_snapshot; }
    News2::ResponseLevel level() const { return News2::responseLevel(m_snapshot); }
    bool isMuted(qint64 now) const { return now < m_muteUntil; }
    qint64 muteUntil() const { return m_muteUntil; }

private:
    News2::Snapshot m_snapshot;
    News2::ResponseLevel m_previousLevel = News2::ResponseLevel::None;
    qint64 m_muteUntil = 0;
};
