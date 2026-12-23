// actor_file.h -- assets/data/actors3d.json being edited: the actors, undo and redo, saving. No window, no drawing.
#pragma once
#include "actor_book.h"

#include <json.hpp>

#include <string>
#include <vector>

namespace toms::next {

class cActorFile {
public:
    bool f_Open(const std::string& l_strPath, std::string& l_strError);
    bool f_Save(std::string& l_strError);
    const cActorBook& f_Book() const { return m_oBook; }
    bool f_Changed() const { return m_oBook.f_Json() != m_jSaved; }

    // One change. What is changed by one drag of the mouse is one step of undo: f_EndEdit when the mouse is up.
    void f_Set(const sActorDef& l_oDef);
    void f_EndEdit() { m_bEditing = false; }
    bool f_Undo();
    bool f_Redo();
    bool f_CanUndo() const { return !m_vUndo.empty(); }
    bool f_CanRedo() const { return !m_vRedo.empty(); }

private:
    std::string m_strPath;
    cActorBook m_oBook;
    nlohmann::json m_jSaved;
    std::vector<nlohmann::json> m_vUndo, m_vRedo;
    bool m_bEditing = false, m_bCrLf = false;
};

}  // namespace toms::next
