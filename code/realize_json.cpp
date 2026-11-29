 #include "models_json.h"

void Json::padding(std::ostream& out, int n ){
    for (int k =0; k<n; ++k) out.put(' ');
}
void Json::esc(std::ostream& out, const std::string& v){
    out.put('"');
    for (unsigned char c:v){
        switch(c){
            case '"': out.write("\\\"",2); break;
            case '\\': out.write("\\\\",2); break;
            case '\n': out.write("\\n",2); break;
            case '\t': out.write("\\t",2); break;
        default:
        if (c <0x20){
            char buf[8];
            snprintf(buf, sizeof buf, "\\u%04x",c);
            out.write(buf,6);
        }else {
            out.put((char)c);
        }

        }
    }
    out.put('"');
}
void Json::dump(std::ostream& out, int indent)const{
    switch(t){
        case Null: out.write("null",4); break;

        case Bool:
        if (b) out.write("true",4);
        else out.write("false",5);
        break;

        case Int:{
            std::string num = std::to_string(i);
            out.write(num.c_str(),num.size());
            break;
        }

        case Str: esc(out,s); break;

        case Arr:{
        if (a.empty()){ out.write("[]",2);break;}
        out.write("[\n",2);
        for (size_t k=0; k<a.size(); ++k){
            padding(out,indent +2);
            a[k].dump(out,indent+2);
            if (k+1 <a.size()) out.write(",\n",2);
            else out.put('\n');
        }
        padding(out,indent);
        out.put(']');
        break;

        }
        case Obj:{
            if (keys.empty()) {out.write("{}",2); break;}
            out.write("{\n",2);
            for (size_t k=0; k<keys.size(); ++k){
                padding(out,indent +2);
                esc(out,keys[k]);
                out.write(": ",2);
                value[k].dump(out,indent +2);
                if (k+1 < keys.size()) out.write(",\n",2);
                else out.put('\n');
            }
        }
        padding(out,indent);
        out.put('}');
        break;
        
    }
}

