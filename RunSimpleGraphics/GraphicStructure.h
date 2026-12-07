#pragma once
struct FrameTag {
    char tag[3];
};
struct FrameDescription1 {
    char tags[3];// = { 'D', '0', '0' };
    DWORD size;
    RECT rcFrame;
    int spotDist;
    unsigned char checksum;// = 0;
};

struct FrameFileSection1 {
    char tags[3];// = { 'F', '0', '0' };
    long long pos;
    unsigned long size;
    unsigned char data[1024];
    unsigned char checksum;// = 0;
};

struct FramePad {
    FrameFileSection1 frame;
    unsigned char pad[6];
};
