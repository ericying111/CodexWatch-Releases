#pragma once
#include "controls.hpp"
#include <stddef.h>

namespace cw {
constexpr int taskLimit=16, eventLimit=32, queueLimit=64;
enum class Kind : uint8_t { Idle, Running, Waiting, Done, Error };
inline int priority(Kind k) {
    return k==Kind::Error ? 4 : k==Kind::Waiting ? 3 : k==Kind::Done ? 2 :
           k==Kind::Running ? 1 : 0;
}
struct Task {
    uint64_t id=0, tile=0;
    uint32_t elapsed=0;
    uint16_t number=0;
    Kind kind=Kind::Idle;
    RunningClock clock;
};
struct Event { Task task; uint64_t id=0; };

inline uint64_t readBE(const uint8_t *p,int n) {
    uint64_t value=0;
    while(n--) value=(value<<8)|*p++;
    return value;
}
inline bool readTask(const uint8_t *p,Task &t) {
    t.id=readBE(p,8); t.number=readBE(p+8,2); t.kind=Kind(p[10]);
    t.elapsed=readBE(p+11,4); t.tile=readBE(p+15,8);
    return t.id && t.number && t.number<=9999 && t.kind<=Kind::Error && t.elapsed<=359999;
}
// Validate all rows in scratch storage before mutating the selected PC or face.
struct Frame {
    int count=0, events=0, week=-1, weekSecs=-1, hours=-1, hourSecs=-1;
    bool offline=false, stale=false;
    Task tasks[taskLimit];
    Event history[eventLimit];
    bool containsTurn(uint64_t id) const {
        for(int i=0;i<count;i++) if(tasks[i].id==id) return true;
        for(int i=0;i<events;i++) if(history[i].task.id==id) return true;
        return false;
    }
    // The bridge keeps a presentation number per chat. Only use a unique
    // match as a focus hint. Timers and cue identities always use full IDs.
    int preferredRow(uint16_t number) const {
        int hint=-1;
        for(int i=0;i<count;i++) if(tasks[i].number==number && tasks[i].kind!=Kind::Idle) {
            if(hint>=0) return -1;
            hint=i;
        }
        return hint;
    }
    bool parse(const uint8_t *p,size_t size) {
        if (size<14 || p[0]>1 || p[1]>taskLimit || p[2]>eventLimit || p[13]>1) return false;
        offline=p[0]; count=p[1]; events=p[2];
        if (size!=size_t(14+23*count+31*events) || (offline && (count || events))) return false;
        week=int8_t(p[3]); weekSecs=int32_t(readBE(p+4,4));
        hours=int8_t(p[8]); hourSecs=int32_t(readBE(p+9,4)); stale=p[13];
        if (week < -1 || week>100 || hours < -1 || hours>100 || weekSecs < -1 ||
            weekSecs>604920 || hourSecs < -1 || hourSecs>18120) return false;
        p+=14;
        for(int i=0;i<count;i++,p+=23) {
            if (!readTask(p,tasks[i]) || (tasks[i].kind==Kind::Idle && count!=1)) return false;
            for(int j=0;j<i;j++) if(tasks[j].id==tasks[i].id) return false;
        }
        for(int i=0;i<events;i++,p+=31) {
            Event &e=history[i]; e.id=readBE(p+23,8);
            if (!e.id || !readTask(p,e.task) || e.task.kind<Kind::Waiting) return false;
        }
        return true;
    }
};

// A live list, an independent, bounded event queue and a temporary presentation.
// Indices may change on every poll. Clocks and user selection follow turn IDs.
struct Deck {
    Task rows[taskLimit], overlay, idle;
    int count=0, selected=0, queued=0;
    bool ready=false, showing=false, manual=false;
    uint32_t shownAt=0;
    Event queue[queueLimit];
    uint64_t seen[128]={};
    uint64_t overlayEvent=0;
    unsigned cursor=0;
    int slot=0;

    void clear() {
        ready=false; showing=false; manual=false; hadCue=false;
        selected=count=queued=slot=0;
        cursor=0; overlayEvent=0;
        overlay=idle=Task{};
        for (auto &s:seen) s=0;
        for (auto &r:rows) r=Task{};
        for (auto &e:queue) e=Event{};
    }
    int find(uint64_t id) const {
        for (int i=0;i<count;++i) if (rows[i].id==id) return i;
        return -1;
    }
    Task current() const {
        if (showing && !manual) {
            int pos=find(overlay.id);
            if (pos>=0 && rows[pos].kind==overlay.kind) return rows[pos];
            return overlay;
        }
        return count ? rows[selected] : idle;
    }
    // Keep a queued presentation in the carousel until its own deadline,
    // even when its row has already dropped out of the PC's live list.
    // An idle title is a fallback, not a second page behind a notification.
    int liveCount() const { return count && rows[0].kind!=Kind::Idle ? count : 0; }
    int extraSlot() const {
        if (!showing || find(overlay.id)>=0) return -1;
        return slot<liveCount() ? slot : liveCount();
    }
    int pageCount() const {
        if (!liveCount()) return showing ? 1 : 0;
        return count+(extraSlot()>=0);
    }
    int position() const {
        if (!liveCount()) return 0;
        int extra=extraSlot();
        if (showing && !manual) return extra>=0 ? extra : find(overlay.id);
        return selected+(extra>=0 && selected>=extra);
    }
    // A fresh completion is foregrounded by its event. Between alerts, saved
    // Done cards rank below ongoing work and arrive newest first from the PC.
    int best(int prefer) const {
        int pick=prefer>=0 && prefer<count && rows[prefer].kind!=Kind::Done ? prefer : -1;
        for(int i=0;i<count;i++) {
            if(rows[i].kind==Kind::Done) continue;
            if(pick<0 || priority(rows[i].kind)>priority(rows[pick].kind)) pick=i;
        }
        return pick<0 ? 0 : pick;
    }
    static void refreshTitle(Task &dest,const Task &src) {
        dest.tile=src.tile;
        dest.number=src.number;
    }
    int retireCompletions(const Frame &f) {
        // A superseded turn disappears from both the current carousel and
        // retransmission journal. A missing row alone is not a revocation.
        // Journal-only alerts (including desktop tests) have no prior card.
        const uint64_t foreground=current().id;
        int prefer=-1;
        for(int i=0;i<count;i++) {
            const Task &old=rows[i];
            if(old.kind!=Kind::Done || f.containsTurn(old.id)) continue;
            const int next=f.preferredRow(old.number);
            // A full carousel can evict a still-valid completion. Do not
            // discard its alert merely because other chats filled the slots.
            if(f.count==taskLimit && next<0) continue;
            if(foreground==old.id) prefer=next;
            if(showing && overlay.id==old.id && overlay.kind==Kind::Done) {
                showing=false;
                overlay=Task{};
                overlayEvent=0;
                slot=0;
            }
            int keep=0;
            for(int j=0;j<queued;j++) {
                if(queue[j].task.id==old.id && queue[j].task.kind==Kind::Done) continue;
                if(keep!=j) queue[keep]=queue[j];
                ++keep;
            }
            queued=keep;
        }
        // Preserve seen[] and the minimum haptic interval, even if a new
        // turn has already finished by the time this packet arrives.
        return prefer;
    }
    void receive(Frame &f,uint32_t now) {
        const uint64_t saved=count ? rows[selected].id : 0;
        const int replacement=retireCompletions(f);
        for(int i=0;i<f.count;i++) {
            Task &next=f.tasks[i];
            int prev=find(next.id);
            if (prev>=0) next.clock=rows[prev].clock;
            next.clock.sync(now,next.elapsed,prev>=0 && rows[prev].kind<=Kind::Waiting);
        }
        count=0;
        for(int i=0;i<f.count;i++) {
            const Task &t=f.tasks[i];
            if (showing && t.id==overlay.id) slot=count;
            if (t.kind==Kind::Idle) idle=t;
            if (t.kind==Kind::Done && !count) {
                idle=t; idle.kind=Kind::Idle; idle.elapsed=0;
            }
            rows[count++]=t;
        }
        int pos=replacement>=0 ? replacement : find(saved);
        if (pos<0) manual=false;
        selected=manual ? pos : best(pos);
        for(int i=0;i<f.events;i++) {
            Event e=f.history[i];
            bool known=false;
            for(auto id:seen) if(id==e.id) {known=true;break;}
            if (known) {
                // Renames can replace or revoke a title while its event waits.
                // Keep the original timer, dwell and one-cue-per-event guard.
                if (showing && overlayEvent==e.id) refreshTitle(overlay,e.task);
                for(int j=0;j<queued;j++)
                    if(queue[j].id==e.id) refreshTitle(queue[j].task,e.task);
                continue;
            }
            if (ready) {
                if (queued==queueLimit) break; // retry from the next journal
                e.task.clock.sync(now,e.task.elapsed,false);
                queue[queued++]=e;
            }
            seen[cursor++%128]=e.id;
        }
        ready=true;
    }
    bool swipe(int step) {
        int pages=pageCount();
        if (pages<2) return false;
        int next=(position()+pages+step)%pages, extra=extraSlot();
        if (next==extra) {manual=false;return true;}
        selected=next-(extra>=0 && next>extra);
        // Returning deliberately to a retained Done is a manual selection,
        // even when the original five-second popup has not finished yet.
        manual=!showing || rows[selected].id!=overlay.id || rows[selected].kind==Kind::Done;
        return true;
    }
    // One cue per event. Holding the card never restarts the cue.
    Kind tick(uint32_t now) {
        if (showing) {
            uint32_t dwell=overlay.kind==Kind::Done ? 5000U : 2000U;
            bool advance=manual && queued && now-cueAt>=900U;
            if(now-shownAt<dwell && !advance) return Kind::Idle;
            // Five seconds controls focus only. The PC retains the actual
            // card for 300 seconds from completion, including across reconnects.
            showing=false;
            if (!manual) selected=best(selected);
        }
        if (!queued) return Kind::Idle;
        if (hadCue && now-cueAt<900U) return Kind::Idle;
        int next=0;
        for(int i=1;i<queued;i++)
            if(priority(queue[i].task.kind)>priority(queue[next].task.kind)) next=i;
        overlay=queue[next].task; overlayEvent=queue[next].id;
        slot=find(overlay.id);
        if (slot<0) slot=liveCount();
        for(int i=next+1;i<queued;i++) queue[i-1]=queue[i];
        --queued;
        showing=hadCue=true; manual=false; shownAt=cueAt=now;
        return overlay.kind;
    }
    bool hadCue=false;
    uint32_t cueAt=0;
};
}
