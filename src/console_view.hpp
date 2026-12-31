#pragma once

namespace console_view {
using shell::String;
constexpr DWORD green=0xff00ff00;
constexpr DWORD white=0xffffffff;
constexpr DWORD gray=0xff808080;
constexpr DWORD red=0xffff5050;
constexpr DWORD cyan=0xff50d0ff;
constexpr DWORD yellow=0xffffe050;

struct Size {
    int width;
    int height;
};
struct Pen {
    ue::Canvas* canvas;
    void* font;
    float scaleX;
    float scaleY;

    Byte* handle() const { return reinterpret_cast<Byte*>(canvas); }
    Size measureText(const String& text) const {
        Size size{};
        if(text.empty()) return size;
        if(nativeExtent(handle(),font,text.c_str(),&size.width,&size.height)) {
            size.width=std::lround(size.width*scaleX);
            size.height=std::lround(size.height*scaleY);
        } else measure(handle(),font,scaleX,scaleY,&size.width,&size.height,text.c_str());
        return size;
    }
    float widthOf(const String& text) const { return float(measureText(text).width); }
    void drawText(float x,float y,DWORD color,const String& text) const {
        if(text.empty() || x>=canvas->clipX) return;
        canvas->color=color;
        canvas->cursorX=x;
        canvas->cursorY=y;
        print(handle(),font,scaleX,scaleY,0,text.c_str());
    }
    void drawPanel(float top,float height) const {
        auto background=ue::findMaterial(L"ConsoleBK");
        if(!background) return;
        const float width=canvas->width;
        const Plane opaque{{1,1,1,1}};
        canvasTile(handle(),background,0,top,width,height,0,0,width,height,0,opaque,{});
    }
};
struct Prompt {
    float x;
    float y;
    float textX;
    float rowHeight;
};

size_t firstVisibleCharacter(const Pen& pen,const Prompt& prompt,const shell::Editor& editor) {
    const float rightLimit=pen.canvas->clipX*.9f;
    size_t first=0;
    while(first<editor.caret) {
        auto beforeCaret=editor.line.substr(first,editor.caret-first);
        if(prompt.textX+pen.widthOf(beforeCaret)<=rightLimit) break;
        ++first;
    }
    return first;
}
void drawInput(const Pen& pen,const Prompt& prompt,const shell::Editor& editor) {
    const auto& line=editor.line;
    const size_t first=firstVisibleCharacter(pen,prompt,editor);
    auto positionOf=[&](size_t character) {
        return prompt.textX+pen.widthOf(line.substr(first,character-first));
    };
    auto drawPart=[&](size_t start,size_t end,DWORD color) {
        start=std::max(start,first);
        if(start<end) pen.drawText(positionOf(start),prompt.y,color,line.substr(start,end-start));
    };
    pen.drawText(prompt.x,prompt.y,green,L"> ");
    for(size_t start=0;start<line.size();) {
        size_t separator=std::min(line.find(L'|',start),line.size());
        size_t nameStart=std::min(line.find_first_not_of(L' ',start),separator);
        size_t nameEnd=std::min(line.find(L' ',nameStart),separator);
        size_t next=std::min(separator+1,line.size());
        bool known=editor.find(line.substr(nameStart,nameEnd-nameStart));
        drawPart(start,nameEnd,known ? cyan : red);
        drawPart(nameEnd,next,white);
        start=next;
    }
    auto suggestion=editor.suggestion();
    pen.drawText(positionOf(line.size()),prompt.y,gray,suggestion.empty() ? editor.hint() : suggestion);
    bool caretVisible=GetTickCount()/500%2==0;
    if(caretVisible) pen.drawText(positionOf(editor.caret),prompt.y,green,L"_");
}

void drawCompletions(const Pen& pen,const Prompt& prompt,const shell::Editor& editor) {
    constexpr int mostRows=10;
    const float rowHeight=prompt.rowHeight;
    const int count=int(editor.items.size());
    const int rows=std::min(count,mostRows);
    const int firstItem=std::clamp(editor.pick-rows/2,0,count-rows);
    const bool showPosition=count>rows;
    const float height=rowHeight*(rows+showPosition);
    const float top=prompt.y-rowHeight*.5f-height;
    float noteColumn=0;
    for(int row=0;row<rows;++row) noteColumn=std::max(noteColumn,pen.widthOf(editor.items[firstItem+row].text));
    noteColumn+=prompt.textX+3*rowHeight;

    pen.drawPanel(top-rowHeight*.25f,height+rowHeight*.5f);
    for(int row=0;row<rows;++row) {
        auto& item=editor.items[firstItem+row];
        bool chosen=firstItem+row==editor.pick;
        float y=top+row*rowHeight;
        pen.drawText(prompt.textX,y,chosen ? yellow : white,item.text);
        pen.drawText(noteColumn,y,chosen ? yellow : gray,item.note);
    }
    if(!showPosition) return;
    auto position=std::to_wstring(editor.pick+1)+L" / "+std::to_wstring(count);
    pen.drawText(prompt.textX,top+rows*rowHeight,green,position);
}

std::vector<String> wrap(const Pen& pen,String text,float width) {
    std::vector<String> parts;
    while(!text.empty()) {
        size_t length=text.size();
        while(length>1) {
            float needed=pen.widthOf(text.substr(0,length));
            if(needed<=width) break;
            length=std::clamp<size_t>(length*width/needed,1,length-1);
        }
        parts.push_back(text.substr(0,length));
        text.erase(0,length);
    }
    return parts;
}
struct Row {
    String text;
    DWORD color;
};
std::vector<Row> visibleRowsFromBottom(const Pen& pen,const Prompt& prompt) {
    const size_t mostRows=std::max(1.f,prompt.y*.6f/prompt.rowHeight);
    const float width=pen.canvas->clipX-prompt.textX*2;
    std::vector<Row> rows;
    if(console_output::scroll)
        rows.push_back({L"Page Down: "+std::to_wstring(console_output::scroll)+L" more",green});
    for(int i=int(console_output::lines.size())-1-console_output::scroll;i>=0;--i) {
        auto& line=console_output::lines[i];
        bool isCommand=line.compare(0,2,L"> ")==0;
        auto parts=wrap(pen,line,width);
        for(auto part=parts.rbegin();part!=parts.rend();++part) {
            if(rows.size()>=mostRows) return rows;
            rows.push_back({*part,isCommand ? cyan : white});
        }
    }
    return rows;
}
void drawOutput(const Pen& pen,const Prompt& prompt) {
    const float rowHeight=prompt.rowHeight;
    if(rowHeight<=0) return;
    auto rows=visibleRowsFromBottom(pen,prompt);
    float bottom=prompt.y-rowHeight*.5f;
    pen.drawPanel(bottom-rowHeight*(rows.size()+.25f),rowHeight*(rows.size()+.5f));
    for(auto& row:rows) {
        bottom-=rowHeight;
        pen.drawText(prompt.x,bottom,row.color,row.text);
    }
}

void draw(const Pen& pen,const shell::Editor& editor) {
    auto canvas=pen.canvas;
    const DWORD savedColor=canvas->color;
    const float x=canvas->cursorX;
    const float y=canvas->cursorY;
    const Prompt prompt{x,y,x+pen.widthOf(L"> "),float(pen.measureText(L"W").height)};
    drawInput(pen,prompt,editor);
    if(!editor.items.empty()) drawCompletions(pen,prompt,editor);
    else if(console_output::shown) drawOutput(pen,prompt);
    canvas->color=savedColor;
    canvas->cursorX=x;
    canvas->cursorY=y;
}
}
