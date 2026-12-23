// actor_view.h -- a 3D fighter behind the battle's cFighterView (docs/gameplay/18_FIGHTER_VIEWS.md): its clips by the names the battle
// asks for. It stands in the scene, not in a box: the battle gives its actor a place and draws it there (f_Actor).
#pragma once

#include "actor3d.h"
#include "fighter_view.h"

#include <cmath>
#include <memory>
#include <string>
#include <utility>

namespace toms {

class cActorFighterView : public cFighterView {
public:
    explicit cActorFighterView(std::unique_ptr<cActor3D> l_upActor) : m_upActor(std::move(l_upActor)) {}
    bool f_Has(const std::string& l_strClip) const override { return m_upActor->f_Has(l_strClip); }
    bool f_Play(const std::string& l_strClip, bool l_bRestart) override { return m_upActor->f_Play(l_strClip, l_bRestart); }
    void f_Stop() override { m_upActor->f_Stop(); }
    const std::string& f_Clip() const override { return m_upActor->f_Clip(); }
    bool f_Finished() const override { return m_upActor->f_Finished(); }
    void f_Update(int l_iDtMs) override { m_upActor->f_Update((float)l_iDtMs); }
    void f_Draw(cIRenderer*, const glm::vec4&) const override {}
    cActor3D* f_Actor() const override { return m_upActor.get(); }

private:
    std::unique_ptr<cActor3D> m_upActor;
};

}  // namespace toms
