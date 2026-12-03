#include "peta_tables.h"
#include <string.h>
typedef struct view {const uint8_t* p;size_t n;} view;
static bool ws(uint8_t c){return c==' '||c=='\t';}
static view trim(view v){while(v.n&&ws(v.p[0])){++v.p;--v.n;}while(v.n&&ws(v.p[v.n-1]))--v.n;return v;}
static uint8_t upper(uint8_t c){return c>='a'&&c<='z'?(uint8_t)(c-32):c;}
static bool prefix(view v,const char* s){size_t n=strlen(s);if(v.n<n)return false;for(size_t i=0;i<n;++i)if(upper(v.p[i])!=upper((uint8_t)s[i]))return false;return true;}
static bool equals(view v,const char* s){return v.n==strlen(s)&&prefix(v,s);}
static bool contains(view v,const char* s){size_t n=strlen(s);for(size_t i=0;n<=v.n&&i<=v.n-n;++i)if(prefix((view){v.p+i,v.n-i},s))return true;return false;}
static bool copy(char* d,size_t capacity,view v){v=trim(v);if(v.n>=capacity||memchr(v.p,0,v.n))return false;memcpy(d,v.p,v.n);d[v.n]=0;return true;}
static bool split(view v,uint8_t delimiter,view* fields,size_t cap,size_t* count,bool parentheses)
{
    size_t n=0,start=0;unsigned depth=0;
    for(size_t i=0;i<v.n;++i){
        if(parentheses&&v.p[i]=='('){if(depth==UINT32_MAX)return false;++depth;}
        else if(parentheses&&v.p[i]==')'){if(!depth)return false;--depth;}
        if(v.p[i]==delimiter&&!depth){if(n==cap)return false;fields[n++]=trim((view){v.p+start,i-start});start=i+1;}
    }
    if(depth||n==cap)return false;
    fields[n++]=trim((view){v.p+start,v.n-start});*count=n;return true;
}
/* XF1 scalar units own the complete remaining suffix, not a bounded
 * array of comma tokens. Validate nesting throughout, but split only the
 * required leading fields. The fixed output field's byte size is the
 * only storage bound on the resulting unit. */
static bool split_scalar_prefix(view v,view* fields,size_t leading,view* unit)
{
    size_t n=0,start=0,depth=0;
    for(size_t i=0;i<v.n;++i){
        if(v.p[i]=='('){++depth;}
        else if(v.p[i]==')'){if(!depth)return false;--depth;}
        else if(v.p[i]==','&&!depth&&n<leading){
            fields[n++]=trim((view){v.p+start,i-start});start=i+1u;
        }
    }
    if(depth||n!=leading)return false;
    *unit=trim((view){v.p+start,v.n-start});return true;
}
static bool first_split(view v,uint8_t c,view* a,view* b)
{for(size_t i=0;i<v.n;++i)if(v.p[i]==c){*a=trim((view){v.p,i});*b=trim((view){v.p+i+1,v.n-i-1});return true;}return false;}
static bool last_word(view v,view* name,view* location)
{
    v=trim(v);size_t i=v.n;while(i&&!ws(v.p[i-1]))--i;
    if(!i||i==v.n)return false;
    *name=trim((view){v.p,i});*location=(view){v.p+i,v.n-i};return name->n!=0;
}
static bool hex_token(view v)
{
    if(!v.n)return false;
    /* Leading zeroes do not enlarge the representable address. Preserve
     * the original text; the 32-bit significant-digit bound remains. */
    size_t i=0;
    while(i<v.n&&v.p[i]=='0')++i;
    if(v.n-i>8u)return false;
    for(;i<v.n;++i){uint8_t c=upper(v.p[i]);if(!((c>='0'&&c<='9')||(c>='A'&&c<='F')))return false;}
    return true;
}
static bool flag_group(view v){return prefix(v,"flagbyte")||prefix(v,"flag_byte");}
static bool valid_format(uint32_t f){return f==MEMS_FW_XF1||f==MEMS_FW_XF3;}
static bool valid_symbol(view v)
{
    if(!v.n)return false;
    for(size_t i=0;i<v.n;++i){uint8_t c=v.p[i];if(c<32||c==127||c==','||c==';')return false;}
    return true;
}
static bool scan(const uint8_t* data,size_t length,uint32_t format,size_t start,
    uint32_t filter,const char* wanted,size_t wanted_n,mems_peta_record* out,
    mems_peta_record_view* raw)
{
    size_t p=0;uint32_t section=0;size_t slot=0;view group={0};bool marker=false;
    if(!data||!length||(!out&&!raw)||!valid_format(format)||start>length||filter>MEMS_PETA_FLAG)return false;
    if(length>=3&&data[0]==0xEF&&data[1]==0xBB&&data[2]==0xBF)p=3;
    while(p<length){
        size_t offset=p;while(p<length&&data[p]!='\r'&&data[p]!='\n')++p;
        size_t rawlen=p-offset;
        if(p<length&&data[p]=='\r')++p;
        if(p<length&&data[p]=='\n')++p;
        view v=trim((view){data+offset,rawlen}),a,b,name={0};uint32_t kind=0;size_t row_slot=SIZE_MAX;
        if(!marker){
            if(!v.n)continue;
            /* Match the explicitly requested format before interpreting
             * any section. A preamble must not hide all subsequent rows,
             * just as with the independent partial header reader. */
            if(!prefix(v,";*")||!contains(v,format==MEMS_FW_XF1?"PETA transfer file":"PETA3 TRANSFER FILE HEADER"))continue;
            marker=true;continue;
        }
        if(!v.n)continue;
        if(prefix(v,";*")){
            if(contains(v,"TUNE CONSTANT INDEX")){section=MEMS_PETA_CONSTANT;continue;}
            if(contains(v,"TUNE MAP INDEX")){section=MEMS_PETA_MAP;continue;}
            if(contains(v,"VOLATILE STORAGE")){section=MEMS_PETA_VOLATILE;continue;}
            if(contains(v,"FLAG INDEX")){section=MEMS_PETA_FLAG;group=(view){0};slot=0;continue;}
            if(format==MEMS_FW_XF1){
                size_t i=2;while(i<v.n&&(v.p[i]=='<'||ws(v.p[i])))++i;
                size_t j=i;while(j<v.n&&v.p[j]!='>'&&!ws(v.p[j]))++j;
                view g={v.p+i,j-i};
                if(flag_group(g)&&valid_symbol(g)){
                    group=g;section=MEMS_PETA_FLAG;slot=0;kind=MEMS_PETA_FLAG_GROUP;name=g;
                }else{if(section==MEMS_PETA_FLAG){section=0;group=(view){0};}continue;}
            }else continue;
        }else if(v.p[0]==';')continue;
        /* XF3 flag group names need not begin with flag_byte: the archive
         * also contains kp_deduced_flt_log and ai_fault_high_log/low_log.
         * Before a flag section is established, only the observed flag_byte
         * group form can end VOLATILE STORAGE implicitly. After that, a
         * two-field symbol,address record establishes the next group. */
        else if(format==MEMS_FW_XF3&&first_split(v,',',&a,&b)&&valid_symbol(a)&&hex_token(b)&&
                (section==MEMS_PETA_FLAG||(section==MEMS_PETA_VOLATILE&&flag_group(a)))){
            group=a;
            section=MEMS_PETA_FLAG;slot=0;kind=MEMS_PETA_FLAG_GROUP;name=a;
        }else if(section==MEMS_PETA_FLAG){
            if(!group.n)continue;
            if(slot==SIZE_MAX)return false;
            row_slot=slot++;
            if(equals(v,"NULL")||equals(v,"%"))continue;
            if(!first_split(v,',',&name,&b))continue;
            kind=MEMS_PETA_FLAG;
        }else if(section>=MEMS_PETA_CONSTANT&&section<=MEMS_PETA_VOLATILE){
            if(format==MEMS_FW_XF3){if(!first_split(v,',',&name,&b))continue;}
            else if(!first_split(v,';',&a,&b)||!last_word(a,&name,&b))continue;
            kind=section;
        }
        if(!kind||!valid_symbol(name)||offset<start||(filter&&filter!=kind))continue;
        if(wanted&&(name.n!=wanted_n||memcmp(name.p,wanted,wanted_n)))continue;
        if(raw){
            mems_peta_record_view r={0};
            r.offset=offset;r.length=rawlen;r.next_offset=p;r.section=kind;r.slot=row_slot;
            r.symbol=(mems_peta_span){(size_t)(name.p-data),name.n};
            if((kind==MEMS_PETA_FLAG||kind==MEMS_PETA_FLAG_GROUP)&&group.n)
                r.group=(mems_peta_span){(size_t)(group.p-data),group.n};
            *raw=r;return true;
        }
        /* Fixed historical structure cannot represent all symbols. Skip
         * only its unrepresentable row, not subsequent records. The span
         * interface retains the entire row without truncation. */
        mems_peta_record r={0};r.offset=offset;r.length=rawlen;r.next_offset=p;r.section=kind;
        if(row_slot!=SIZE_MAX&&row_slot>=UINT32_MAX)continue;
        r.slot=row_slot==SIZE_MAX?UINT32_MAX:(uint32_t)row_slot;
        if(!copy(r.symbol,sizeof(r.symbol),name))continue;
        if((kind==MEMS_PETA_FLAG||kind==MEMS_PETA_FLAG_GROUP)&&!copy(r.group,sizeof(r.group),group))continue;
        *out=r;return true;
    }
    return false;
}
bool mems_manager_peta_next_record(const uint8_t* data,size_t length,uint32_t format,size_t start,mems_peta_record* out)
{return scan(data,length,format,start,0,NULL,0,out,NULL);}
bool mems_manager_peta_find_symbol(const uint8_t* data,size_t length,uint32_t format,size_t start,uint32_t section,const char* symbol,size_t symbol_length,mems_peta_record* out)
{if(!symbol||!valid_symbol((view){(const uint8_t*)symbol,symbol_length}))return false;return scan(data,length,format,start,section,symbol,symbol_length,out,NULL);}
bool mems_manager_peta_next_record_view(const uint8_t* data,size_t length,uint32_t format,size_t start,mems_peta_record_view* out)
{return scan(data,length,format,start,0,NULL,0,NULL,out);}
bool mems_manager_peta_find_symbol_view(const uint8_t* data,size_t length,uint32_t format,size_t start,uint32_t section,const char* symbol,size_t symbol_length,mems_peta_record_view* out)
{if(!symbol||!valid_symbol((view){(const uint8_t*)symbol,symbol_length}))return false;return scan(data,length,format,start,section,symbol,symbol_length,NULL,out);}

/* Generic token view, including empty tokens and arbitrary-size fields.
 * Validate the selected range and balanced parentheses before publishing
 * a span. No interpretation or implicit field limit. */
bool mems_manager_peta_next_token(const uint8_t* data,size_t length,mems_peta_span range,
    size_t* cursor,uint8_t delimiter,bool parentheses,mems_peta_span* out)
{
    if(!data||!cursor||!out||range.offset>length||range.length>length-range.offset||
       *cursor==SIZE_MAX||*cursor>range.length)return false;
    size_t begin=*cursor,depth=0,end=range.length;
    bool separator=false;
    for(size_t i=begin;i<range.length;++i){
        uint8_t c=data[range.offset+i];
        if(parentheses&&c=='(')++depth;
        else if(parentheses&&c==')'){if(!depth)return false;--depth;}
        else if(c==delimiter&&!depth){end=i;separator=true;break;}
    }
    if(depth)return false;
    view token=trim((view){data+range.offset+begin,end-begin});
    mems_peta_span result={(size_t)(token.p-data),token.n};
    *out=result;*cursor=separator?end+1:SIZE_MAX;return true;
}
static bool row_view(const uint8_t* data,size_t length,const mems_peta_record* row,view* v)
{
    if(!data||!row||row->offset>length||row->length>length-row->offset||!row->length)return false;
    *v=trim((view){data+row->offset,row->length});
    return !memchr(v->p,'\r',v->n)&&!memchr(v->p,'\n',v->n)&&!memchr(v->p,0,v->n);
}
bool mems_manager_peta_scalar_fields(const uint8_t* data,size_t length,uint32_t format,const mems_peta_record* row,mems_peta_scalar* out)
{
    mems_peta_scalar r={0};view v,a,b,name,loc,t[16];size_t n;
    if(!out||!valid_format(format)||!row_view(data,length,row,&v)||
       (row->section!=MEMS_PETA_CONSTANT&&row->section!=MEMS_PETA_VOLATILE))return false;
    if(format==MEMS_FW_XF3){
        if(!split(v,',',t,16,&n,true)||n!=9)return false;
        if(!copy(r.symbol,sizeof(r.symbol),t[0])||!copy(r.location,sizeof(r.location),t[1])||
           !copy(r.type,sizeof(r.type),t[2])||!copy(r.offset,sizeof(r.offset),t[3])||
           !copy(r.scale,sizeof(r.scale),t[4])||!copy(r.minimum,sizeof(r.minimum),t[5])||
           !copy(r.maximum,sizeof(r.maximum),t[6])||!copy(r.unit,sizeof(r.unit),t[7])||
           !copy(r.visibility,sizeof(r.visibility),t[8]))return false;
    }else{
        if(!first_split(v,';',&a,&b)||!last_word(a,&name,&loc)||
           !copy(r.symbol,sizeof(r.symbol),name))return false;
        if(row->section==MEMS_PETA_VOLATILE){
            view second,type,aux,rest,unit;
            if(!first_split(b,';',&second,&rest)||!first_split(rest,';',&type,&b)||
               !first_split(b,';',&aux,&rest)||loc.n+second.n+1>=sizeof(r.location))return false;
            memcpy(r.location,loc.p,loc.n);r.location[loc.n]=';';
            memcpy(r.location+loc.n+1,second.p,second.n);
            if(!copy(r.type,sizeof(r.type),type)||!copy(r.auxiliary,sizeof(r.auxiliary),aux)||
               !split_scalar_prefix(rest,t,2u,&unit))return false;
            if(!copy(r.offset,sizeof(r.offset),t[0])||!copy(r.scale,sizeof(r.scale),t[1]))return false;
            /* Preserve everything after second comma, including extra unit tokens. */
            if(!copy(r.unit,sizeof(r.unit),unit))return false;
        }else{
            view unit;
            if(!copy(r.location,sizeof(r.location),loc)||!split_scalar_prefix(b,t,3u,&unit)||
               !copy(r.type,sizeof(r.type),t[0])||!copy(r.offset,sizeof(r.offset),t[1])||
               !copy(r.scale,sizeof(r.scale),t[2])||
               !copy(r.unit,sizeof(r.unit),unit))return false;
        }
    }
    if(!r.symbol[0]||!r.location[0]||!r.type[0]||!r.offset[0]||!r.scale[0])return false;
    *out=r;return true;
}
bool mems_manager_peta_map_fields(const uint8_t* data,size_t length,uint32_t format,const mems_peta_record* row,mems_peta_map* out)
{
    mems_peta_map r={0};view v,a,b,name,index,t[MEMS_PETA_MAP_MAX_FIELDS+2];size_t n,first;
    if(!out||!valid_format(format)||!row_view(data,length,row,&v)||row->section!=MEMS_PETA_MAP)return false;
    if(format==MEMS_FW_XF3){
        if(!split(v,',',t,MEMS_PETA_MAP_MAX_FIELDS+2,&n,true)||n<3)return false;
        name=t[0];index=t[1];first=2;
    }else{
        if(!first_split(v,';',&a,&b)||!last_word(a,&name,&index)||
           !split(b,',',t,MEMS_PETA_MAP_MAX_FIELDS+2,&n,true))return false;
        first=0;
    }
    if(n-first>MEMS_PETA_MAP_MAX_FIELDS||!copy(r.symbol,sizeof(r.symbol),name)||
       !copy(r.index,sizeof(r.index),index)||!r.symbol[0]||!r.index[0])return false;
    for(size_t i=first;i<n;++i)if(!copy(r.fields[i-first],sizeof(r.fields[0]),t[i]))return false;
    r.count=(uint32_t)(n-first);*out=r;return true;
}
bool mems_manager_peta_flag_fields(const uint8_t* data,size_t length,const mems_peta_record* row,mems_peta_flag* out)
{
    mems_peta_flag r={0};view v,a,b,c,rest,d,tail={0};
    if(!out||!row_view(data,length,row,&v)||row->section!=MEMS_PETA_FLAG||
       !memchr(row->group,0,sizeof(row->group))||!row->group[0]||row->slot==UINT32_MAX||
       !first_split(v,',',&a,&b)||!first_split(b,',',&c,&rest))return false;
    if(!first_split(rest,',',&d,&tail)){d=rest;tail=(view){rest.p+rest.n,0};}
    if(!copy(r.symbol,sizeof(r.symbol),a)||!copy(r.first_state,sizeof(r.first_state),c)||
       !copy(r.second_state,sizeof(r.second_state),d)||!copy(r.trailing,sizeof(r.trailing),tail))return false;
    memcpy(r.group,row->group,sizeof(r.group));r.slot=row->slot;*out=r;return true;
}
