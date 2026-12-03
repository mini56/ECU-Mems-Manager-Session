#include "peta_tables.h"
#include <stdio.h>
#include <string.h>
static unsigned checks,failures;
#define CHECK(x) do{++checks;if(!(x)){++failures;fprintf(stderr,"FAIL %d %s\n",__LINE__,#x);}}while(0)
#define NEXT(s,f,p,r) mems_manager_peta_next_record((const uint8_t*)s,strlen(s),f,p,r)
#define FIND(s,f,p,k,n,r) mems_manager_peta_find_symbol((const uint8_t*)s,strlen(s),f,p,k,n,strlen(n),r)
int main(void)
{
    const char xf1[]=";* PETA transfer file created today\r\n;*<<< TUNE CONSTANT INDEX >>>*\r\n"
      "Tune ptr offset     0   ;2,0,1,%\r\n"
      "asap_inj_ovrd_v[1]   318 ;-4,0,0.001,mS\r\n"
      ";*<<< TUNE MAP INDEX >>>*\r\n"
      "max_ign_ct_id       0   ;0,0.1,a_filt_bat,,,,0,0.1,ms\r\n"
      ";*<<< VOLATILE STORAGE >>>*\r\n"
      "a_filt_clnt         01;F8;W;DEAD;-40,0.002757,degC\r\n"
      ";*<<< flagbyte4 >>>*\r\n%\r\n"
      "a_clnt_cur_flt,Coolant sensor ok,Coolant sensor fault\r\n";
    const char xf3[]=";* PETA3 TRANSFER FILE HEADER\n;*<<< TUNE CONSTANT INDEX >>>*\n"
      "a_bat_backup          ,00BC,B,0,0.1,0,255,volts,V\n"
      ";*<<< TUNE MAP INDEX >>>*\n"
      "vvt_outer_db         ,35,-273.2,0.1,ms_oil_temp,,,,,SW,0,0.1,0,720,deg,V\n"
      ";*<<< VOLATILE STORAGE >>>*\n"
      "flag_byte_28        ,0231,SB,0,1,0,255,NULL,H\n"
      "pg_elapsed_flow_tim? ,01e0,SB,0,1,0,6,(Not running,Decreasing,Invalid),V\n"
      "flag_byte_28        ,0231\nNULL\n"
      "pd_ram_size_warning,non vol ram area not too large,non vol ram area too large\n"
      "ma_link_conflict,No ISO 9141 conflicts detected,ISO 9141 link has conflicted,%\n"
      "kp_deduced_flt_log   ,05b8\n"
      "vs_sensor_fault_log,Road speed sensor ok,Road speed input has been faulty\n"
      "jl_link_failure_log,Jatco link OK,Jatco link failure logged\nNULL\n"
      "ai_fault_high_log   ,0590\n"
      "ai_fault_high_log[0],Bit clear,Bit set\n";
    mems_peta_record row,old;mems_peta_scalar s;mems_peta_map m;mems_peta_flag g;
    size_t p=0,count=0;
    while(NEXT(xf1,MEMS_FW_XF1,p,&row)){CHECK(row.next_offset>p);p=row.next_offset;++count;}
    CHECK(count==6);
    CHECK(FIND(xf1,MEMS_FW_XF1,0,MEMS_PETA_CONSTANT,"Tune ptr offset",&row));
    CHECK(mems_manager_peta_scalar_fields((const uint8_t*)xf1,strlen(xf1),MEMS_FW_XF1,&row,&s));
    CHECK(!strcmp(s.location,"0")&&!strcmp(s.type,"2")&&!strcmp(s.unit,"%"));
    CHECK(FIND(xf1,MEMS_FW_XF1,0,MEMS_PETA_CONSTANT,"asap_inj_ovrd_v[1]",&row));
    CHECK(mems_manager_peta_scalar_fields((const uint8_t*)xf1,strlen(xf1),MEMS_FW_XF1,&row,&s)&&!strcmp(s.type,"-4"));
    CHECK(FIND(xf1,MEMS_FW_XF1,0,MEMS_PETA_VOLATILE,"a_filt_clnt",&row));
    CHECK(mems_manager_peta_scalar_fields((const uint8_t*)xf1,strlen(xf1),MEMS_FW_XF1,&row,&s));
    CHECK(!strcmp(s.location,"01;F8")&&!strcmp(s.auxiliary,"DEAD")&&!strcmp(s.offset,"-40"));
    CHECK(FIND(xf1,MEMS_FW_XF1,0,MEMS_PETA_MAP,"max_ign_ct_id",&row));
    CHECK(mems_manager_peta_map_fields((const uint8_t*)xf1,strlen(xf1),MEMS_FW_XF1,&row,&m));
    CHECK(!strcmp(m.index,"0")&&m.count==9&&!strcmp(m.fields[2],"a_filt_bat"));
    CHECK(FIND(xf1,MEMS_FW_XF1,0,MEMS_PETA_FLAG,"a_clnt_cur_flt",&row)&&row.slot==1);
    CHECK(mems_manager_peta_flag_fields((const uint8_t*)xf1,strlen(xf1),&row,&g)&&!strcmp(g.group,"flagbyte4"));
    CHECK(FIND(xf3,MEMS_FW_XF3,0,MEMS_PETA_VOLATILE,"pg_elapsed_flow_tim?",&row));
    CHECK(mems_manager_peta_scalar_fields((const uint8_t*)xf3,strlen(xf3),MEMS_FW_XF3,&row,&s));
    CHECK(!strcmp(s.unit,"(Not running,Decreasing,Invalid)")&&!strcmp(s.visibility,"V"));
    CHECK(FIND(xf3,MEMS_FW_XF3,0,MEMS_PETA_MAP,"vvt_outer_db",&row));
    CHECK(mems_manager_peta_map_fields((const uint8_t*)xf3,strlen(xf3),MEMS_FW_XF3,&row,&m)&&!strcmp(m.index,"35"));
    CHECK(FIND(xf3,MEMS_FW_XF3,0,MEMS_PETA_FLAG_GROUP,"flag_byte_28",&row));
    CHECK(FIND(xf3,MEMS_FW_XF3,row.next_offset,MEMS_PETA_FLAG,"pd_ram_size_warning",&row)&&row.slot==1);
    CHECK(FIND(xf3,MEMS_FW_XF3,row.next_offset,MEMS_PETA_FLAG,"ma_link_conflict",&row)&&row.slot==2);
    CHECK(mems_manager_peta_flag_fields((const uint8_t*)xf3,strlen(xf3),&row,&g)&&!strcmp(g.trailing,"%"));
    CHECK(FIND(xf3,MEMS_FW_XF3,0,MEMS_PETA_FLAG_GROUP,"kp_deduced_flt_log",&row));
    CHECK(!strcmp(row.group,"kp_deduced_flt_log"));
    CHECK(FIND(xf3,MEMS_FW_XF3,row.next_offset,MEMS_PETA_FLAG,"vs_sensor_fault_log",&row)&&row.slot==0);
    CHECK(mems_manager_peta_flag_fields((const uint8_t*)xf3,strlen(xf3),&row,&g)&&!strcmp(g.group,"kp_deduced_flt_log"));
    CHECK(FIND(xf3,MEMS_FW_XF3,row.next_offset,MEMS_PETA_FLAG,"jl_link_failure_log",&row)&&row.slot==1);
    CHECK(FIND(xf3,MEMS_FW_XF3,row.next_offset,MEMS_PETA_FLAG_GROUP,"ai_fault_high_log",&row));
    CHECK(FIND(xf3,MEMS_FW_XF3,row.next_offset,MEMS_PETA_FLAG,"ai_fault_high_log[0]",&row)&&row.slot==0);
    CHECK(!strcmp(row.group,"ai_fault_high_log"));
    memcpy(&old,&row,sizeof(row));
    CHECK(!FIND(xf3,MEMS_FW_XF3,0,0,"absent",&row)&&!memcmp(&row,&old,sizeof(row)));
    CHECK(!NEXT(xf3,MEMS_FW_XF1,0,&row));
    CHECK(!NEXT(xf3,MEMS_FW_XF3,SIZE_MAX,&row));
    row.offset=SIZE_MAX;CHECK(!mems_manager_peta_flag_fields((const uint8_t*)xf3,strlen(xf3),&row,&g));
    {
        char doc[4096],name[161],group[161];memset(name,'A',160);name[160]=0;
        memset(group,'G',160);group[160]=0;
        int n=snprintf(doc,sizeof(doc),";* PETA3 TRANSFER FILE HEADER\n;* TUNE MAP INDEX\n%s,00",name);
        CHECK(n>0&&(size_t)n<sizeof(doc));
        size_t used=(size_t)n;
        for(unsigned j=0;j<40;++j){memcpy(doc+used,",x",2);used+=2;}
        n=snprintf(doc+used,sizeof(doc)-used,"\nshort,1,x\n;* FLAG INDEX\n%s,1234\nNULL\nflag,off,on\nnormal,1234\nnext,off,on\n",group);
        CHECK(n>0&&(size_t)n<sizeof(doc)-used);used+=(size_t)n;
        mems_peta_record_view v;
        CHECK(mems_manager_peta_next_record_view((const uint8_t*)doc,used,MEMS_FW_XF3,0,&v));
        CHECK(v.symbol.length==160&&!memcmp(doc+v.symbol.offset,name,160));
        CHECK(mems_manager_peta_find_symbol_view((const uint8_t*)doc,used,MEMS_FW_XF3,0,MEMS_PETA_MAP,name,160,&v));
        size_t cursor=0,tokens=0;mems_peta_span range={v.offset,v.length},token;
        while(mems_manager_peta_next_token((const uint8_t*)doc,used,range,&cursor,',',true,&token))++tokens;
        CHECK(tokens==42&&cursor==SIZE_MAX);
        CHECK(mems_manager_peta_next_record((const uint8_t*)doc,used,MEMS_FW_XF3,0,&row)&&!strcmp(row.symbol,"short"));
        CHECK(mems_manager_peta_find_symbol_view((const uint8_t*)doc,used,MEMS_FW_XF3,0,MEMS_PETA_FLAG,"flag",4,&v));
        CHECK(v.slot==1&&v.group.length==160&&!memcmp(doc+v.group.offset,group,160));
        CHECK(FIND(doc,MEMS_FW_XF3,0,MEMS_PETA_FLAG,"next",&row)&&row.slot==0&&!strcmp(row.group,"normal"));
        const char nonascii[]=";* PETA3 TRANSFER FILE HEADER\n;* TUNE MAP INDEX\ncaf\xE9,1,x\n";
        const char symbol[]="caf\xE9";
        CHECK(mems_manager_peta_find_symbol_view((const uint8_t*)nonascii,sizeof(nonascii)-1,MEMS_FW_XF3,0,MEMS_PETA_MAP,symbol,sizeof(symbol)-1,&v));
        CHECK(v.symbol.length==sizeof(symbol)-1&&!memcmp(nonascii+v.symbol.offset,symbol,sizeof(symbol)-1));
        const char preamble3[]="archive note\n;* TUNE MAP INDEX\nnot_a_record,1,x\n;* PETA3 TRANSFER FILE HEADER\n;* TUNE MAP INDEX\nactual,2,x\n";
        CHECK(NEXT(preamble3,MEMS_FW_XF3,0,&row)&&!strcmp(row.symbol,"actual"));
        CHECK(!FIND(preamble3,MEMS_FW_XF3,0,MEMS_PETA_MAP,"not_a_record",&row));
        CHECK(mems_manager_peta_next_record_view((const uint8_t*)preamble3,sizeof(preamble3)-1,MEMS_FW_XF3,0,&v)&&v.symbol.length==6&&!memcmp(preamble3+v.symbol.offset,"actual",6));
        const char preamble1[]="archive note\n;* TUNE CONSTANT INDEX\nwrong 0 ;2,0,1,%\n;* PETA transfer file\n;* TUNE CONSTANT INDEX\nactual 0 ;2,0,1,%\n";
        CHECK(NEXT(preamble1,MEMS_FW_XF1,0,&row)&&!strcmp(row.symbol,"actual"));
        CHECK(!FIND(preamble1,MEMS_FW_XF1,0,MEMS_PETA_CONSTANT,"wrong",&row));
        CHECK(mems_manager_peta_next_record_view((const uint8_t*)preamble1,sizeof(preamble1)-1,MEMS_FW_XF1,0,&v)&&v.symbol.length==6&&!memcmp(preamble1+v.symbol.offset,"actual",6));
        const char no_marker[]=";* TUNE MAP INDEX\nactual,2,x\n";
        CHECK(!NEXT(no_marker,MEMS_FW_XF3,0,&row));
        CHECK(!mems_manager_peta_next_record_view((const uint8_t*)no_marker,sizeof(no_marker)-1,MEMS_FW_XF3,0,&v));
        const uint8_t text[]="a,(b,c),,";
        range=(mems_peta_span){0,sizeof(text)-1};cursor=0;
        const size_t sizes[]={1,5,0,0};
        for(size_t j=0;j<4;++j)CHECK(mems_manager_peta_next_token(text,sizeof(text)-1,range,&cursor,',',true,&token)&&token.length==sizes[j]);
        CHECK(cursor==SIZE_MAX&&!mems_manager_peta_next_token(text,sizeof(text)-1,range,&cursor,',',true,&token));
    }
    {
        /* A unit with many comma-separated elements still fits its actual
         * 512-byte output field. Both XF1 scalar paths must retain it. */
        char unit[513],doc[1024];
        for(unsigned section=0;section<2u;++section)
        for(unsigned length=1;length<=512u;++length){
            for(unsigned k=0;k<length;++k)unit[k]=(k%2u)?',':'x';
            unit[length]=0;
            const int n=snprintf(doc,sizeof(doc),";* PETA transfer file\n;* %s\n%s%s\n",
                section?"VOLATILE STORAGE":"TUNE CONSTANT INDEX",
                section?"item 01;F8;W;DEAD;0,1,":"item 0 ;2,0,1,",unit);
            CHECK(n>0&&(size_t)n<sizeof(doc));
            CHECK(NEXT(doc,MEMS_FW_XF1,0,&row));
            memset(&s,0xCD,sizeof(s));mems_peta_scalar saved=s;
            const bool ok=mems_manager_peta_scalar_fields((const uint8_t*)doc,(size_t)n,MEMS_FW_XF1,&row,&s);
            CHECK(ok==(length<sizeof(s.unit)));
            if(ok)CHECK(!strcmp(s.unit,unit)&&!strcmp(s.symbol,"item"));
            else CHECK(!memcmp(&s,&saved,sizeof(s)));
        }
        const char invalid[]=";* PETA transfer file\n;* TUNE CONSTANT INDEX\nitem 0 ;2,0,1,(a,b\n";
        CHECK(NEXT(invalid,MEMS_FW_XF1,0,&row));
        CHECK(!mems_manager_peta_scalar_fields((const uint8_t*)invalid,sizeof(invalid)-1,MEMS_FW_XF1,&row,&s));
    }
    {
        char doc[2048],address[512];
        memset(address,'0',sizeof(address)-1u);address[sizeof(address)-1u]=0;
        memcpy(address+sizeof(address)-9u,"aBcD0123",8u);
        const int n=snprintf(doc,sizeof(doc),";* PETA3 TRANSFER FILE HEADER\n;* FLAG INDEX\nlong_group,%s\nflag_a,off,on\nnormal,1234\nflag_b,off,on\n",address);
        CHECK(n>0&&(size_t)n<sizeof(doc));
        mems_peta_record_view v;
        CHECK(FIND(doc,MEMS_FW_XF3,0,MEMS_PETA_FLAG_GROUP,"long_group",&row));
        CHECK(mems_manager_peta_find_symbol_view((const uint8_t*)doc,(size_t)n,MEMS_FW_XF3,0,MEMS_PETA_FLAG_GROUP,"long_group",10,&v));
        mems_peta_span range={v.offset,v.length},token;size_t cursor=0;
        CHECK(mems_manager_peta_next_token((const uint8_t*)doc,(size_t)n,range,&cursor,',',false,&token)&&token.length==10);
        CHECK(mems_manager_peta_next_token((const uint8_t*)doc,(size_t)n,range,&cursor,',',false,&token)&&token.length==sizeof(address)-1u&&!memcmp(doc+token.offset,address,token.length));
        CHECK(FIND(doc,MEMS_FW_XF3,0,MEMS_PETA_FLAG,"flag_a",&row)&&row.slot==0&&!strcmp(row.group,"long_group"));
        CHECK(FIND(doc,MEMS_FW_XF3,0,MEMS_PETA_FLAG,"flag_b",&row)&&row.slot==0&&!strcmp(row.group,"normal"));
        const char invalid[]=";* PETA3 TRANSFER FILE HEADER\n;* FLAG INDEX\noverflow,000100000000\nmalformed,00000G\nvalid,0000000000\nactual,off,on\n";
        CHECK(!FIND(invalid,MEMS_FW_XF3,0,MEMS_PETA_FLAG_GROUP,"overflow",&row));
        CHECK(!FIND(invalid,MEMS_FW_XF3,0,MEMS_PETA_FLAG_GROUP,"malformed",&row));
        CHECK(FIND(invalid,MEMS_FW_XF3,0,MEMS_PETA_FLAG_GROUP,"valid",&row));
        CHECK(FIND(invalid,MEMS_FW_XF3,0,MEMS_PETA_FLAG,"actual",&row)&&row.slot==0&&!strcmp(row.group,"valid"));
    }
    printf("PETA_TABLES %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
