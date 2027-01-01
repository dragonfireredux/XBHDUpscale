static U32 *screen;
static int pitch, height;

static void rect(int x,int y,int w,int h,U32 color) {
    if(x<0 || y<0 || x+w>pitch || y+h>height) return;
    for(int row=y;row<y+h;row++)
        for(int i=x;i<x+w;i++) screen[row*pitch+i]=color|0xff000000u;
}

static void text(int x,int y,int z,const char *s) {
    static const unsigned char font[][7]={
        {14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},{30,1,1,14,1,1,30},
        {2,6,10,18,31,2,2},{31,16,16,30,1,1,30},{14,16,16,30,17,17,14},{31,1,2,4,8,8,8},
        {14,17,17,14,17,17,14},{14,17,17,15,1,1,14},{0,4,4,0,4,4,0},{0},{0},
        {0,0,31,0,31,0,0},{0,8,4,2,4,8,0},{14,17,1,2,4,0,4},{0},
        {14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{15,16,16,16,16,16,15},
        {30,17,17,17,17,17,30},{31,16,16,30,16,16,31},{31,16,16,30,16,16,16},
        {15,16,16,23,17,17,15},{17,17,17,31,17,17,17},{14,4,4,4,4,4,14},
        {7,2,2,2,2,18,12},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},
        {17,27,21,21,17,17,17},{17,25,25,21,19,19,17},{14,17,17,17,17,17,14},
        {30,17,17,30,16,16,16},{14,17,17,17,21,18,13},{30,17,17,30,20,18,17},
        {15,16,16,14,1,1,30},{31,4,4,4,4,4,4},{17,17,17,17,17,17,14},
        {17,17,17,17,17,10,4},{17,17,17,21,21,21,10},{17,17,10,4,10,17,17},
        {17,17,10,4,4,4,4},{31,1,2,4,8,16,31},
        ['a'-'0']={0,0,14,1,15,17,15},['c'-'0']={0,0,15,16,16,16,15},
        ['e'-'0']={0,0,14,17,31,16,14},['l'-'0']={12,4,4,4,4,4,14},
        ['p'-'0']={0,0,30,17,17,17,30},['s'-'0']={0,0,15,16,14,1,30}
    };
    for(;*s;s++,x+=6*z) {
        if(*s=='/') for(int i=0;i<7;i++) rect(x+(4-i*2/3)*z,y+i*z,z,z,WHITE);
        if(*s=='p') rect(x,y+7*z,z,2*z,WHITE);
        if(*s<'0'||*s>'s') continue;
        for(int j=0;j<7;j++) for(int i=0;i<5;i++)
            if(font[*s-'0'][j]&(16>>i)) rect(x+z*i,y+z*j,z,z,WHITE);
    }
}

static void page(U32 *p,int w,int h) {
    screen=p; pitch=w; height=h;
    rect(0,0,w,h,BLACK);
}

static void center(int y,int z,const char *s) {
    text((pitch-(6*(int)strlen(s)-1)*z)/2,y,z,s);
}

static void intro(U32 *p) {
    const U32 bars[]={WHITE,0xbfbf00,0x00bfbf,0x00bf00,0xbf00bf,0xbf0000,0x0000bf,BLACK};
    page(p,1280,720);
    center(21,5,"XBHDUpscale");
    for(int i=0;i<8;i++) rect(160*i,88,160,632,bars[i]);
}

static void circle(int x,int y,int r) {
    int a=pitch/16,b=height/12;
    for(int j=-r*b;j<=r*b;j++) for(int i=-r*a;i<=r*a;i++) {
        int d=i*i*b*b+j*j*a*a;
        if(d<=r*r*a*a*b*b && d>(r*a-2)*(r*a-2)*b*b)
            screen[(y*b+j)*pitch+x*a+i]=0xffffffff;
    }
}

static void label(U32 *p,XupFrame f,int input) {
    screen=p; pitch=f.width; height=f.height;
    int pal=height==576;
    rect(pitch/4+1,5*height/12+1,pitch/2-1,height/6-1,BLACK);
    if(input) center(height/2-26,3,pal?"PAL SOURCE":"NTSC SOURCE");
    else center(height/2-26,3,pal?(f.wide?"PAL 16:9 720P":"PAL 4:3 720P"):
                                  (f.wide?"NTSC 16:9 720P":"NTSC 4:3 720P"));
    center(height/2+10,2,input?(pal?"720 X 576":"640 X 480"):
                                (pal?"720X576 > 1280X720":"640X480 > 1280X720"));
}

static void chart(U32 *source,XupFrame f) {
    page(source,f.width,f.height);
    for(int x=0;x<pitch;x+=pitch/16) rect(x,0,1,height,WHITE);
    for(int y=0;y<height;y+=height/12) rect(0,y,pitch,1,WHITE);
    rect(pitch-1,0,1,height,WHITE);
    rect(0,height-1,pitch,1,WHITE);
    for(int x=2;x<=14;x+=12) for(int y=2;y<=10;y+=8) circle(x,y,1);
    circle(8,6,5);
    rect(5*pitch/16+1,1,6*pitch/16-1,height/12-1,BLACK);
    center((height/12-27)/2,3,"XBHDUpscale");
    label(source,f,1);
}
