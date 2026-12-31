#pragma once
#include "completion.hpp"
#include "console_output.hpp"
#include "console_history.hpp"
#include "console_view.hpp"

namespace console {
using shell::String;
shell::Editor editor;

ue::Console* current() {
    auto viewport=ue::viewport();
    auto interactions=viewport ? viewport->interactions : nullptr;
    return interactions ? interactions->console : nullptr;
}
bool typing(const ue::Console* console) {
    return console && console->flags&ue::consoleIsVisible;
}
FStringView* typedText(ue::Console* console) {
    static ue::Property* property;
    if(!property) property=ue::find<ue::Property>(L"Engine.Console.TypedStr");
    return property ? &ue::At<FStringView>(console,property->offset) : nullptr;
}
String toString(const FStringView& text) {
    return text.size>1 ? String(text.data,text.size-1) : String();
}
void readGameText(const FStringView& gameText) {
    auto text=toString(gameText);
    if(text!=editor.line) editor.set(text);
}
void writeGameText(FStringView& gameText) {
    if(toString(gameText)!=editor.line) bindings::assign(&gameText,editor.line.c_str());
}

void copyLine() {
    if(!OpenClipboard(display::window)) return;
    const size_t bytes=(editor.line.size()+1)*sizeof(wchar_t);
    auto memory=GlobalAlloc(GMEM_MOVEABLE,bytes);
    auto target=memory ? GlobalLock(memory) : nullptr;
    if(target) {
        memcpy(target,editor.line.c_str(),bytes);
        GlobalUnlock(memory);
        EmptyClipboard();
    }
    bool copied=target && SetClipboardData(CF_UNICODETEXT,memory);
    if(memory && !copied) GlobalFree(memory);
    CloseClipboard();
}
void paste() {
    constexpr size_t longestPaste=500;
    if(!OpenClipboard(display::window)) return;
    auto memory=GetClipboardData(CF_UNICODETEXT);
    auto source=memory ? static_cast<const wchar_t*>(GlobalLock(memory)) : nullptr;
    if(source) {
        String text(source,std::min(wcslen(source),longestPaste));
        for(auto& character:text) if(character<L' ') character=L' ';
        editor.insert(text);
        GlobalUnlock(memory);
    }
    CloseClipboard();
}
void close() {
    console_output::shown=false;
    bindings::pressKey(ue::viewport()->interactions,VK_ESCAPE);
}

bool scroll(int code) {
    constexpr int page=10;
    constexpr int wheelStep=3;
    switch(code) {
    case VK_PRIOR: console_output::scrollBy(page); return true;
    case VK_NEXT: console_output::scrollBy(-page); return true;
    case bindings::wheelUp: console_output::scrollBy(wheelStep); return true;
    case bindings::wheelDown: console_output::scrollBy(-wheelStep); return true;
    default: return false;
    }
}
bool runShortcut(int code) {
    switch(code) {
    case 'C': copyLine(); return true;
    case 'V': paste(); return true;
    case 'L': console_output::clear(); return true;
    case 'D':
        if(!editor.line.empty()) return false;
        close();
        return true;
    default: return false;
    }
}
std::optional<shell::Key> controlKey(int code) {
    switch(code) {
    case VK_LEFT: return shell::WordLeft;
    case VK_RIGHT: return shell::WordRight;
    case VK_BACK: return shell::KillWord;
    case VK_DELETE: return shell::KillNext;
    case 'A': return shell::Home;
    case 'B': return shell::Left;
    case 'D': return shell::Delete;
    case 'E': return shell::End;
    case 'F': return shell::Right;
    case 'H': return shell::Backspace;
    case 'K': return shell::KillEnd;
    case 'N': return shell::Down;
    case 'P': return shell::Up;
    case 'U': return shell::KillStart;
    case 'W': return shell::KillWord;
    case 'Y': return shell::Yank;
    default: return {};
    }
}
std::optional<shell::Key> plainKey(int code) {
    switch(code) {
    case VK_LEFT: return shell::Left;
    case VK_RIGHT: return shell::Right;
    case VK_HOME: return shell::Home;
    case VK_END: return shell::End;
    case VK_UP: return shell::Up;
    case VK_DOWN: return shell::Down;
    case VK_BACK: return shell::Backspace;
    case VK_DELETE: return shell::Delete;
    case VK_RETURN: return shell::Enter;
    case VK_ESCAPE: return shell::Escape;
    case VK_TAB: return GetKeyState(VK_SHIFT)<0 ? shell::BackTab : shell::Tab;
    default: return {};
    }
}
bool edit(shell::Key key) {
    if(editor.key(key)) return true;
    if(key==shell::Escape && editor.line.empty()) console_output::shown=false;
    if(key==shell::Enter && !editor.line.empty()) {
        editor.remember();
        console_history::save(editor.history);
    }
    return false;
}
bool press(ue::Console* console,int code) {
    auto gameText=typedText(console);
    if(!gameText) return false;
    readGameText(*gameText);
    completion::refresh(editor.commands);
    if(scroll(code)) return true;
    bool control=GetKeyState(VK_CONTROL)<0;
    if(control && runShortcut(code)) {
        writeGameText(*gameText);
        return true;
    }
    auto key=control ? controlKey(code) : std::nullopt;
    if(!key) key=plainKey(code);
    if(!key) return false;
    bool used=edit(*key);
    writeGameText(*gameText);
    return used;
}

void reopen(ue::InteractionMaster* interactions,ue::Console* console) {
    const Byte savedKey=console->consoleKey;
    console->consoleKey=VK_TAB;
    bindings::pressKey(interactions,VK_TAB);
    console->consoleKey=savedKey;
}
int run(ue::InteractionMaster* interactions,ue::Console* console) {
    if(editor.line.empty()) return bindings::pressKey(interactions,VK_RETURN);
    console_output::begin(editor.line);
    int handled=bindings::pressKey(interactions,VK_RETURN);
    console_output::end();
    console_output::shown=console_output::written && !ue::menuIsOpen();
    bool closedByGame=current()==console && !typing(console);
    if(console_output::shown && closedByGame) reopen(interactions,console);
    return handled;
}

using KeyType=int (__thiscall *)(Byte*,int,int);
KeyType keyType;
int __fastcall onCharacter(Byte* interactions,void*,int key,int character) {
    constexpr int controlBackspace=127;
    auto console=current();
    auto gameText=typing(console) ? typedText(console) : nullptr;
    if(!gameText) return keyType(interactions,key,character);
    if(character==controlBackspace) return 1;
    readGameText(*gameText);
    const auto before=editor.line;
    int result=keyType(interactions,key,character);
    auto after=toString(*gameText);
    bool appended=after.size()>before.size() && after.compare(0,before.size(),before)==0;
    if(appended) {
        editor.insert(after.substr(before.size()));
        writeGameText(*gameText);
    }
    return result;
}
bool install(Byte* engineModule) {
    auto characterCall=engineModule+0x104707;
    keyType=KeyType(engineModule+0x4f25);
    editor.arguments=completion::arguments;
    editor.history=console_history::load();
    if(memcmp(characterCall,"\xe8\x19\x08\xf0\xff",5)) return false;
    return branch(characterCall,onCharacter,5);
}

void draw(Byte* canvas,void* font,float scaleX,float scaleY) {
    auto console=current();
    auto gameText=console ? typedText(console) : nullptr;
    if(!gameText) return;
    readGameText(*gameText);
    completion::refresh(editor.commands);
    console_view::draw({reinterpret_cast<ue::Canvas*>(canvas),font,scaleX,scaleY},editor);
}
}
