#pragma once

// Saves contain a translated title, not a key. Match the chapter after the
// timestamp and keep the original prefix, including the game's spacing.
Text saveTitle(Text value) {
    if(*value<L'0' || *value>L'9') return value;
    Text title=value+wcsspn(value,L"0123456789:/.- \t");
    if(!*title || !wmemchr(value,L':',title-value)) return value;
    static const auto keys=[] {
        Dictionary index;
        for(auto& pack:packs) {
            for(Text id:{L"144",L"145",L"146",L"147",L"148",L"149",L"150",L"151",
                         L"152",L"153",L"154",L"156",L"156a",L"157",L"158",L"159"}) {
                wchar_t key[20];
                swprintf(key,20,L"menuitems_%ls",id);
                if(auto name=lookup(pack,L"HpMenu",0,key)) index.emplace(name,key);
            }
        }
        return index;
    }();
    auto it=keys.find(title);
    if(it==keys.end()) return value;
    auto name=lookup(text.pack(),L"HpMenu",0,it->second.c_str());
    if(!name || !wcscmp(title,name)) return value;
    static std::wstring line;
    line.assign(value,title);
    line+=name;
    return line.c_str();
}
