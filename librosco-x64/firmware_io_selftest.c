#include "firmware_io.h"
#include <stdio.h>
#include <string.h>
static unsigned checks,failures;
#define CHECK(x) do{++checks;if(!(x)){++failures;fprintf(stderr,"FAIL %d %s\n",__LINE__,#x);}}while(0)
#define PARSE(fn,s,out) fn((const uint8_t*)(s),strlen(s),(out))
int main(void)
{
    char digest[65],saved[65];mems_firmware_header h,old;
    const uint8_t abc[]={'a','b','c'},abd[]={'a','b','d','e'};
    CHECK(mems_manager_firmware_sha256(NULL,0,digest));
    CHECK(!strcmp(digest,"e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"));
    CHECK(mems_manager_firmware_sha256(abc,sizeof(abc),digest));
    CHECK(!strcmp(digest,"ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"));
    memcpy(saved,digest,sizeof(saved));CHECK(!mems_manager_firmware_sha256(NULL,1,digest));
    CHECK(!memcmp(saved,digest,sizeof(saved)));
    mems_firmware_difference d;
    CHECK(mems_manager_firmware_compare_bytes(abc,3,abc,3,&d)&&d.identical&&d.common_prefix==3&&d.first_difference==UINT64_MAX);
    CHECK(mems_manager_firmware_compare_bytes(abc,3,abd,4,&d)&&!d.identical&&d.common_prefix==2&&d.different_bytes==2&&d.first_difference==2&&d.last_difference==3);
    const uint8_t xyz[]={'a','x','c'};
    CHECK(mems_manager_firmware_compare_bytes(abc,3,xyz,3,&d)&&d.common_suffix==1&&d.different_bytes==1&&d.first_difference==1&&d.last_difference==1);
    CHECK(mems_manager_firmware_compare_bytes(NULL,0,NULL,0,&d)&&d.identical);
    CHECK(mems_manager_firmware_compare_bytes(NULL,0,abc,3,&d)&&d.first_difference==0&&d.last_difference==2&&d.different_bytes==3);
    CHECK(!mems_manager_firmware_compare_bytes(NULL,1,abc,3,&d));
    mems_firmware_file r;size_t found=9999u;
    memset(&r,0x5A,sizeof(r));mems_firmware_file previous=r;
    CHECK(!mems_manager_firmware_identify_bytes(abc,3,0,&found,&r));
    CHECK(found==9999u&&!memcmp(&r,&previous,sizeof(r)));
    /* Exact archive header excerpts; files outside the header are not parsed. */
    const char xf1[]=";* PETA transfer file created 12/05/1993 Time 16:06 from file OCLIP000.rcp\r\n"
      ";*<<<< Code Size >>>>*\r\n;7000\r\n;*<<<< Tune Area Start >>>>*\r\n;8700\r\n"
      ";*<<<< Tune Area Size >>>>*\r\n2304\r\n;*<<<< ECU SOFTWARE IDENTIFICATION >>>>*\r\n"
      "IDENT 91 00 00\r\n;*<<<< TUNE CONSTANT INDEX >>>>*\r\n";
    CHECK(PARSE(mems_manager_firmware_parse_xf1,xf1,&h));
    CHECK(h.format==MEMS_FW_XF1&&!strcmp(h.reference,"OCLIP000")&&h.identity==0x910000u&&h.code_size==0x7000u&&h.tune_start==0x8700u&&h.tune_size==2304u);
    CHECK(h.present==31u);
    const char xf3[]=";* <<<<< PETA3 TRANSFER FILE HEADER >>>>>\r\nPHYSICAL LAYER = RS232\r\nENDIAN = LITTLE\r\n"
      "DOWNLOAD ADDRESS = 2000\r\nCODE SIZE = 8000\r\nTUNE AREA START ADDRESS = 9500\r\nTUNE AREA SIZE = 0B00\r\n"
      "ECU IDENTIFICATION = TBP7F015, 90, 00, 15\r\n;*<<< TUNE CONSTANT INDEX >>>*\r\n";
    CHECK(PARSE(mems_manager_firmware_parse_xf3,xf3,&h));
    CHECK(h.present==255u&&h.identity==0x900015u&&h.tune_size==0xB00u&&h.endian==1&&!strcmp(h.reference,"TBP7F015"));
    const char mems3[]=";* PETA3 TRANSFER FILE HEADER\nECU TYPE = MEMS3_0\nPHYSICAL LAYER = ISO9141\nENDIAN = BIG\n"
      "ECU IDENTIFICATION = klrhi013\nCODE SIZE = 37a8\n;* TUNE CONSTANT INDEX\n";
    CHECK(PARSE(mems_manager_firmware_parse_xf3,mems3,&h));
    CHECK(h.endian==2&&!(h.present&MEMS_FW_HDR_ID)&&!strcmp(h.reference,"KLRHI013")&&!strcmp(h.ecu_type,"MEMS3_0"));
    const char placeholder[]=";* PETA3 TRANSFER FILE HEADER\nECU IDENTIFICATION = <ident>, B1, 00, 00\nCODE SIZE = 1d92\n;* TUNE CONSTANT INDEX\n";
    CHECK(PARSE(mems_manager_firmware_parse_xf3,placeholder,&h));
    CHECK(!(h.present&MEMS_FW_HDR_REFERENCE)&&h.identity==0xB10000u);
    /* A byte is a numeric token, not a mandatory two-character slice.
     * Check every possible byte in each of the three positions, both
     * source formats, unpadded and padded representations. */
    {
        for(unsigned fmt=0;fmt<2u;++fmt)
        for(unsigned position=0;position<3u;++position)
        for(unsigned value=0;value<256u;++value)
        for(unsigned style=0;style<3u;++style){
            char fields[3][16],doc[320];
            unsigned values[3]={0x91u,0x0Bu,0x02u};
            values[position]=value;
            for(unsigned k=0;k<3u;++k)
                snprintf(fields[k],sizeof(fields[k]),style==0u?"%X":style==1u?"%02x":"%06X",values[k]);
            const int n=fmt?snprintf(doc,sizeof(doc),
                ";* PETA3 TRANSFER FILE HEADER\nECU IDENTIFICATION = ABCD1234, %s ,\t%s,%s\n;* TUNE CONSTANT INDEX\n",fields[0],fields[1],fields[2]):
                snprintf(doc,sizeof(doc),";* PETA transfer file from file ABCD1234.rcp\nIDENT %s\t%s %s\n;* TUNE CONSTANT INDEX\n",fields[0],fields[1],fields[2]);
            const uint32_t want=(values[0]<<16)|(values[1]<<8)|values[2];
            mems_firmware_header strict={0},partial_header={0};
            bool section=false;size_t issues=999;
            CHECK(n>0&&(size_t)n<sizeof(doc));
            CHECK((fmt?mems_manager_firmware_parse_xf3((const uint8_t*)doc,(size_t)n,&strict):
                mems_manager_firmware_parse_xf1((const uint8_t*)doc,(size_t)n,&strict)));
            CHECK((strict.present&MEMS_FW_HDR_ID)&&strict.identity==want&&!strcmp(strict.reference,"ABCD1234"));
            CHECK(mems_manager_firmware_parse_header_partial((const uint8_t*)doc,(size_t)n,
                fmt?MEMS_FW_XF3:MEMS_FW_XF1,&partial_header,&issues,&section)&&section&&!issues&&
                partial_header.identity==want&&(partial_header.present&MEMS_FW_HDR_ID));
        }
        const char* invalid[2][6]={{"100 00 01","01 100 01","01 00 100","01 00","01 00 01 02","01 G 01"},
            {"100,00,01","01,100,01","01,00,100","01,,01","01,00,01,02","01,G,01"}};
        for(unsigned fmt=0;fmt<2u;++fmt)for(unsigned j=0;j<6u;++j){
            char doc[320];
            const int n=fmt?snprintf(doc,sizeof(doc),
                ";* PETA3 TRANSFER FILE HEADER\nECU IDENTIFICATION = ABCD1234,%s\nCODE SIZE = 8000\n;* TUNE CONSTANT INDEX\n",invalid[fmt][j]):
                snprintf(doc,sizeof(doc),";* PETA transfer file from file ABCD1234.rcp\nIDENT %s\n;* Code Size\n;8000\n;* TUNE CONSTANT INDEX\n",invalid[fmt][j]);
            mems_firmware_header strict=h,partial_header={0};
            bool section=false;size_t issues=0;
            CHECK(!(fmt?mems_manager_firmware_parse_xf3((const uint8_t*)doc,(size_t)n,&strict):
                mems_manager_firmware_parse_xf1((const uint8_t*)doc,(size_t)n,&strict))&&!memcmp(&strict,&h,sizeof(h)));
            CHECK(mems_manager_firmware_parse_header_partial((const uint8_t*)doc,(size_t)n,
                fmt?MEMS_FW_XF3:MEMS_FW_XF1,&partial_header,&issues,&section)&&section&&issues==1&&
                !(partial_header.present&MEMS_FW_HDR_ID)&&partial_header.code_size==0x8000u&&
                !strcmp(partial_header.reference,"ABCD1234"));
        }
    }
    old=h;
    CHECK(!PARSE(mems_manager_firmware_parse_xf1,xf3,&h));
    CHECK(!PARSE(mems_manager_firmware_parse_xf3,xf1,&h));
    CHECK(!PARSE(mems_manager_firmware_parse_xf3,";* PETA3 TRANSFER FILE HEADER\nCODE SIZE = FFFFFFFFF\n;* TUNE CONSTANT INDEX\n",&h));
    CHECK(!PARSE(mems_manager_firmware_parse_xf3,";* PETA3 TRANSFER FILE HEADER\nCODE SIZE = 1\nCODE SIZE = 2\n;* TUNE CONSTANT INDEX\n",&h));
    CHECK(!memcmp(&h,&old,sizeof(h)));
    for(size_t i=0;i<strlen(xf3);++i){
        /* Truncated after full marker may be a valid header, but not earlier. */
        const char* section=strstr(xf3,"TUNE CONSTANT INDEX");
        if(i<(size_t)(section-xf3)+strlen("TUNE CONSTANT INDEX"))
            CHECK(!mems_manager_firmware_parse_xf3((const uint8_t*)xf3,i,&h));
    }
    {
        static const char partial[]=";* PETA3 TRANSFER FILE HEADER\nECU IDENTIFICATION = AB-12_X,90,00,15\nCODE SIZE = INVALID\nTUNE AREA SIZE = B00\n;* TUNE CONSTANT INDEX\n";
        size_t issues=0;bool section=false;
        CHECK(mems_manager_firmware_parse_header_partial((const uint8_t*)partial,sizeof(partial)-1,MEMS_FW_XF3,&h,&issues,&section));
        CHECK(issues==1&&section&&h.identity==0x900015u&&!strcmp(h.reference,"AB-12_X")&&h.tune_size==0xB00u&&!(h.present&MEMS_FW_HDR_CODE_SIZE));
        static const char extended[]=";* PETA3 TRANSFER FILE HEADER \xE9\nECU IDENTIFICATION = \xE9,90,00,15\nCODE SIZE = 8000\n;* TUNE CONSTANT INDEX \xE9\n";
        CHECK(mems_manager_firmware_parse_header_partial((const uint8_t*)extended,sizeof(extended)-1,MEMS_FW_XF3,&h,&issues,&section));
        CHECK(section&&h.identity==0x900015u&&h.code_size==0x8000u&&(h.present&MEMS_FW_HDR_REFERENCE)&&
              (unsigned char)h.reference[0]==0xE9u&&h.reference[1]==0&&issues>=3);
        static const char text_fields[]=";* PETA3 TRANSFER FILE HEADER\nECU TYPE = type\xE9\nPHYSICAL LAYER = bus\xF1\nECU IDENTIFICATION = A-\xE9,90,00,15\nCODE SIZE = 8000\n;* TUNE CONSTANT INDEX\n";
        CHECK(mems_manager_firmware_parse_header_partial((const uint8_t*)text_fields,sizeof(text_fields)-1,MEMS_FW_XF3,&h,&issues,&section));
        CHECK(section&&issues==3&&h.identity==0x900015u&&h.code_size==0x8000u&&
              !strcmp(h.ecu_type,"type\xE9")&&!strcmp(h.physical_layer,"bus\xF1")&&
              !strcmp(h.reference,"A-\xE9"));
        static const char control_fields[]=";* PETA3 TRANSFER FILE HEADER\nECU TYPE = type\x01\nPHYSICAL LAYER = bus\x7F\nECU IDENTIFICATION = A\x01,90,00,15\nCODE SIZE = 8000\n;* TUNE CONSTANT INDEX\n";
        CHECK(mems_manager_firmware_parse_header_partial((const uint8_t*)control_fields,sizeof(control_fields)-1,MEMS_FW_XF3,&h,&issues,&section));
        CHECK(section&&h.identity==0x900015u&&h.code_size==0x8000u&&
              !(h.present&(MEMS_FW_HDR_REFERENCE|MEMS_FW_HDR_PHYSICAL|MEMS_FW_HDR_ECU_TYPE)));
        old=h;
        CHECK(!PARSE(mems_manager_firmware_parse_xf3,text_fields,&h)&&!memcmp(&h,&old,sizeof(h)));
        static const char preamble[]="archive note\nCODE SIZE = 9999\n;* PETA3 TRANSFER FILE HEADER\nCODE SIZE = 8000\n;* TUNE CONSTANT INDEX\n";
        CHECK(mems_manager_firmware_parse_header_partial((const uint8_t*)preamble,sizeof(preamble)-1,MEMS_FW_XF3,&h,&issues,&section));
        CHECK(section&&issues==2&&h.present==MEMS_FW_HDR_CODE_SIZE&&h.code_size==0x8000);
        old=h;
        CHECK(!PARSE(mems_manager_firmware_parse_xf3,preamble,&h)&&!memcmp(&h,&old,sizeof(h)));
        static const char xf1_missing[]="archive note\n;* PETA transfer file from file ABCD1234.rcp\n;* Code Size\nIDENT 91 00 01\n;* Tune Area Size\n2304\n;* TUNE CONSTANT INDEX\n";
        CHECK(mems_manager_firmware_parse_header_partial((const uint8_t*)xf1_missing,sizeof(xf1_missing)-1,MEMS_FW_XF1,&h,&issues,&section));
        CHECK(section&&issues==2&&h.present==(MEMS_FW_HDR_REFERENCE|MEMS_FW_HDR_ID|MEMS_FW_HDR_TUNE_SIZE)&&h.identity==0x910001u&&h.tune_size==2304);
        old=h;
        CHECK(!PARSE(mems_manager_firmware_parse_xf1,xf1_missing,&h)&&!memcmp(&h,&old,sizeof(h)));
        static const char unrecognized[]="CODE SIZE = 8000\n;* TUNE CONSTANT INDEX\n";
        CHECK(!mems_manager_firmware_parse_header_partial((const uint8_t*)unrecognized,sizeof(unrecognized)-1,MEMS_FW_XF3,&h,&issues,&section)&&!memcmp(&h,&old,sizeof(h)));
        const char prefix[]=";* PETA3 TRANSFER FILE HEADER\n";
        const char suffix[]="CODE SIZE = 7000\n;* TUNE CONSTANT INDEX\n";
        static uint8_t long_header[70000];
        memcpy(long_header,prefix,sizeof(prefix)-1);memset(long_header+sizeof(prefix)-1,'\n',sizeof(long_header)-sizeof(prefix)+1);
        memcpy(long_header+sizeof(long_header)-sizeof(suffix),suffix,sizeof(suffix)-1);
        CHECK(mems_manager_firmware_parse_xf3(long_header,sizeof(long_header)-1,&h)&&h.code_size==0x7000);
    }
    wchar_t directory[MAX_PATH],path[MAX_PATH];
    DWORD n=GetTempPathW(MAX_PATH,directory);
    if(n&&n<MAX_PATH&&GetTempFileNameW(directory,L"mfw",0,path)){
        FILE* fp=NULL;CHECK(_wfopen_s(&fp,path,L"wb")==0&&fp!=NULL);
        if(fp){CHECK(fwrite(abc,1,3,fp)==3);CHECK(fclose(fp)==0);}
        uint8_t buffer[4]={0xAA,0xAA,0xAA,0xAA};size_t len=999;
        CHECK(mems_manager_firmware_read_file(path,NULL,0,&len)&&len==3);
        len=999;CHECK(!mems_manager_firmware_read_file(path,buffer,2,&len)&&len==999&&buffer[0]==0xAA);
        CHECK(mems_manager_firmware_read_file(path,buffer,sizeof(buffer),&len)&&len==3&&!memcmp(buffer,abc,3)&&buffer[3]==0xAA);
        /* A file larger than the former cap remains queryable; a small
         * buffer still cannot be overwritten. No large allocation needed. */
        fp=NULL;CHECK(_wfopen_s(&fp,path,L"wb")==0&&fp!=NULL);
        if(fp){
            CHECK(_fseeki64(fp,(int64_t)MEMS_FW_MAX_FILE_BYTES,SEEK_SET)==0);
            CHECK(fputc(0x5A,fp)!=EOF);CHECK(fclose(fp)==0);
        }
        len=999;CHECK(mems_manager_firmware_read_file(path,NULL,0,&len)&&len==(size_t)MEMS_FW_MAX_FILE_BYTES+1u);
        len=999;memset(buffer,0xAA,sizeof(buffer));
        CHECK(!mems_manager_firmware_read_file(path,buffer,sizeof(buffer),&len)&&len==999&&buffer[0]==0xAA);
        CHECK(DeleteFileW(path));
        memset(buffer,0xAA,sizeof(buffer));len=999;
        CHECK(!mems_manager_firmware_read_file(path,buffer,sizeof(buffer),&len)&&len==999&&
            buffer[0]==0xAA&&buffer[1]==0xAA&&buffer[2]==0xAA&&buffer[3]==0xAA);
        CHECK(!mems_manager_firmware_read_file(path,NULL,0,&len)&&len==999);
    }else CHECK(false);
    printf("FIRMWARE_IO %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
