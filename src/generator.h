/* OpenSimplex2 3D translated from original Simplex.java, KdotJPG. */
#define PRIME_X 0x5205402B9270C86FULL
#define PRIME_Y 0x598CD327003817B5ULL
#define PRIME_Z 0x5BCC226E9FA0BACBULL
#define HASH_MULTIPLIER 0x53A3F72DEEC546F5ULL
#define SEED_FLIP_3D (0ULL-0x52D547B2E96ED629ULL)
#define RSQUARED_3D 0.6f
static unsigned long long seed;
static const float rawgrad[]={
             2.22474487139f,       2.22474487139f,      -1.0f,                 0.0f,
             2.22474487139f,       2.22474487139f,       1.0f,                 0.0f,
             3.0862664687972017f,  1.1721513422464978f,  0.0f,                 0.0f,
             1.1721513422464978f,  3.0862664687972017f,  0.0f,                 0.0f,
            -2.22474487139f,       2.22474487139f,      -1.0f,                 0.0f,
            -2.22474487139f,       2.22474487139f,       1.0f,                 0.0f,
            -1.1721513422464978f,  3.0862664687972017f,  0.0f,                 0.0f,
            -3.0862664687972017f,  1.1721513422464978f,  0.0f,                 0.0f,
            -1.0f,                -2.22474487139f,      -2.22474487139f,       0.0f,
             1.0f,                -2.22474487139f,      -2.22474487139f,       0.0f,
             0.0f,                -3.0862664687972017f, -1.1721513422464978f,  0.0f,
             0.0f,                -1.1721513422464978f, -3.0862664687972017f,  0.0f,
            -1.0f,                -2.22474487139f,       2.22474487139f,       0.0f,
             1.0f,                -2.22474487139f,       2.22474487139f,       0.0f,
             0.0f,                -1.1721513422464978f,  3.0862664687972017f,  0.0f,
             0.0f,                -3.0862664687972017f,  1.1721513422464978f,  0.0f,
            
            -2.22474487139f,      -2.22474487139f,      -1.0f,                 0.0f,
            -2.22474487139f,      -2.22474487139f,       1.0f,                 0.0f,
            -3.0862664687972017f, -1.1721513422464978f,  0.0f,                 0.0f,
            -1.1721513422464978f, -3.0862664687972017f,  0.0f,                 0.0f,
            -2.22474487139f,      -1.0f,                -2.22474487139f,       0.0f,
            -2.22474487139f,       1.0f,                -2.22474487139f,       0.0f,
            -1.1721513422464978f,  0.0f,                -3.0862664687972017f,  0.0f,
            -3.0862664687972017f,  0.0f,                -1.1721513422464978f,  0.0f,
            -2.22474487139f,      -1.0f,                 2.22474487139f,       0.0f,
            -2.22474487139f,       1.0f,                 2.22474487139f,       0.0f,
            -3.0862664687972017f,  0.0f,                 1.1721513422464978f,  0.0f,
            -1.1721513422464978f,  0.0f,                 3.0862664687972017f,  0.0f,
            -1.0f,                 2.22474487139f,      -2.22474487139f,       0.0f,
             1.0f,                 2.22474487139f,      -2.22474487139f,       0.0f,
             0.0f,                 1.1721513422464978f, -3.0862664687972017f,  0.0f,
             0.0f,                 3.0862664687972017f, -1.1721513422464978f,  0.0f,
            -1.0f,                 2.22474487139f,       2.22474487139f,       0.0f,
             1.0f,                 2.22474487139f,       2.22474487139f,       0.0f,
             0.0f,                 3.0862664687972017f,  1.1721513422464978f,  0.0f,
             0.0f,                 1.1721513422464978f,  3.0862664687972017f,  0.0f,
             2.22474487139f,      -2.22474487139f,      -1.0f,                 0.0f,
             2.22474487139f,      -2.22474487139f,       1.0f,                 0.0f,
             1.1721513422464978f, -3.0862664687972017f,  0.0f,                 0.0f,
             3.0862664687972017f, -1.1721513422464978f,  0.0f,                 0.0f,
             2.22474487139f,      -1.0f,                -2.22474487139f,       0.0f,
             2.22474487139f,       1.0f,                -2.22474487139f,       0.0f,
             3.0862664687972017f,  0.0f,                -1.1721513422464978f,  0.0f,
             1.1721513422464978f,  0.0f,                -3.0862664687972017f,  0.0f,
             2.22474487139f,      -1.0f,                 2.22474487139f,       0.0f,
             2.22474487139f,       1.0f,                 2.22474487139f,       0.0f,
             1.1721513422464978f,  0.0f,                 3.0862664687972017f,  0.0f,
             3.0862664687972017f,  0.0f,                 1.1721513422464978f,  0.0f,
        };
static float grad3(unsigned long long x,unsigned long long y,unsigned long long z,float a,float b,float c){unsigned long long h=(seed^x^y^z)*HASH_MULTIPLIER; h^=(unsigned long long)((long long)h>>58); unsigned i=((unsigned)h&1020)%192;return (float)(rawgrad[i]/0.07969837668935331)*a+(float)(rawgrad[i+1]/0.07969837668935331)*b+(float)(rawgrad[i+2]/0.07969837668935331)*c;}
static int fastRound(double x){return (int)(x<0?x-0.5:x+0.5);}
static float noise3_UnrotatedBase(double xr,double yr,double zr){

        // Get base points and offsets.
        int xrb = fastRound(xr), yrb = fastRound(yr), zrb = fastRound(zr);
        float xri = (float)(xr - xrb), yri = (float)(yr - yrb), zri = (float)(zr - zrb);

        // -1 if positive, 1 if negative.
        int xNSign = (int)(-1.0f - xri) | 1, yNSign = (int)(-1.0f - yri) | 1, zNSign = (int)(-1.0f - zri) | 1;

        // Compute absolute values, using the above as a shortcut. This was faster in my tests for some reason.
        float ax0 = xNSign * -xri, ay0 = yNSign * -yri, az0 = zNSign * -zri;

        // Prime pre-multiplication for hash.
        unsigned long long xrbp = xrb * PRIME_X, yrbp = yrb * PRIME_Y, zrbp = zrb * PRIME_Z;

        // Loop: Pick an edge on each lattice copy.
        float value = 0;
        float a = (RSQUARED_3D - xri * xri) - (yri * yri + zri * zri);
        unsigned long long pSeed = seed;
        for (int l = 0; ; l++) {

            // Closest point on cube.
            if (a > 0) {
                value += (a * a) * (a * a) * grad3(xrbp, yrbp, zrbp, xri, yri, zri);
            }

            // Second-closest point.
            if (ax0 >= ay0 && ax0 >= az0) {
                float b = a + ax0 + ax0;
                if (b > 1) {
                    b -= 1;
                    value += (b * b) * (b * b) * grad3(xrbp - xNSign * PRIME_X, yrbp, zrbp, xri + xNSign, yri, zri);
                }
            }
            else if (ay0 > ax0 && ay0 >= az0) {
                float b = a + ay0 + ay0;
                if (b > 1) {
                    b -= 1;
                    value += (b * b) * (b * b) * grad3(xrbp, yrbp - yNSign * PRIME_Y, zrbp, xri, yri + yNSign, zri);
                }
            }
            else
            {
                float b = a + az0 + az0;
                if (b > 1) {
                    b -= 1;
                    value += (b * b) * (b * b) * grad3(xrbp, yrbp, zrbp - zNSign * PRIME_Z, xri, yri, zri + zNSign);
                }
            }

            // Break from loop if we're done, skipping updates below.
            if (l == 1) break;

            // Update absolute value.
            ax0 = 0.5f - ax0;
            ay0 = 0.5f - ay0;
            az0 = 0.5f - az0;

            // Update relative coordinate.
            xri = xNSign * ax0;
            yri = yNSign * ay0;
            zri = zNSign * az0;

            // Update falloff.
            a += (0.75f - ax0) - (ay0 + az0);

            // Update prime for hash.
            xrbp += (xNSign >> 1) & PRIME_X;
            yrbp += (yNSign >> 1) & PRIME_Y;
            zrbp += (zNSign >> 1) & PRIME_Z;

            // Update the reverse sign indicators.
            xNSign = -xNSign;
            yNSign = -yNSign;
            zNSign = -zNSign;

            // And finally update the seed for the other lattice copy.
            seed ^= SEED_FLIP_3D;
        }

        seed = pSeed;

        return value;
    }

static float noise3(double x,double y,double z){double xy=x+y,s2=xy*-0.21132486540518713,zz=z*0.577350269189626;return noise3_UnrotatedBase(x+s2+zz,y+s2+zz,xy*-0.577350269189626+zz);}
static double ab(double v){return v<0?-v:v;}
static const int scales[]={1,4,8,16,32,64,128,512,2048,8192};
static double ns(int x,int y,int scale,int layer){return noise3((double)x/scales[scale],(double)y/scales[scale],(layer+10*scale)*100);}
static const double weights[3][10]={{.01,.02,.04,.08,.16,.32,.64,.05,.04,.01},{.005,.01,.02,.01,.02,.05,.1,.2,.7,.2},{.02,.04,.07,.1,.4,.3,.1,.05,.02,.01}};
static double climate(int x,int y,int k){double v=0;for(int i=0;i<10;i++)v+=ns(x,y,i,9-k)*weights[k][i];return v;}
static float bw(float t,float h,float m,float a,float b,float c){float x=t-a,y=h-b,z=m-c;return 1.f/(x*x+y*y+z*z);}
static int surface_biome(int x,int y){float t=climate(x,y,0),h=climate(x,y,1),m=climate(x,y,2);float w[7];w[0]=bw(t,h,m,-.25f,0,.3f);w[1]=bw(t,h,m,.3f,0,-.6f);w[2]=bw(t,h,m,-.1f,0,.5f);float a=-h*4;w[3]=a*a*a*a*a;float d=ab(ns(x,y,6,9)-ns(x,y,6,8));w[4]=d<.05f?10:.5f/d;w[5]=d<.55f/3?3:.55f/d;a=h*3-1;float a2=a*a,a4=a2*a2;w[6]=a4*a4*a4*a;int b=0;for(int i=1;i<7;i++)if(w[i]>w[b])b=i;
 return b;}
static int surface(int x,int y){int b=surface_biome(x,y);double v=ab(ns(x,y,5,0)-ns(x,y,5,1)),mv=ab(ab(ns(x,y,3,0)-ns(x,y,3,1))-ns(x,y,3,2));
 if(b==3||b==4)return WATER;if(b==5)return SAND;if(b==6)return ROCK;if(b==2)return ns(x,y,0,0)<.6?TREE:GRASS;if(b==1){if(v>.5&&mv<.5)return ROCK;return ns(x,y,2,0)<-.25&&ns(x,y,0,1)<-.4?CACTUS:SAND;}if(v>.75&&mv<.35)return ROCK;if(ns(x,y,3,2)<-.6&&ns(x,y,0,0)<.4)return TREE;if(ns(x,y,4,2)+ns(x,y,2,0)<-.6&&ns(x,y,0,1)<-.4)return FLOWER;return GRASS;}
static int cave(int x,int y){double v=ab(ns(x,y,4,0)-ns(x,y,4,1)),m=ab(ab(ns(x,y,3,0)-ns(x,y,3,1))-ns(x,y,3,2)),n=ab(ab(ns(x,y,3,3)-ns(x,y,3,4))-ns(x,y,3,5)),w=ab(ab(ns(x,y,3,6)-ns(x,y,3,7))-ns(x,y,3,8));if(v>.25&&w<.35)return WATER;if((v>.125&&m<.20)||n<.25)return DIRT;if(ns(x,y,3,9)>.65)return IRON;if(ns(x,y,4,3)>.8)return LAPIS;return ROCK;}

/* Original Level.getTreeType noise and SurfaceBiome flower metadata. Zero remains legacy oak/hash. */
static int treevariant19(int x,int y){int k=(int)(ab(noise3(x/32.0,y/32.0,-100)-noise3(x/32.0,y/32.0,-200))*3-1.5);return k<0||k>=7?1:k+1;}
static int flowervariant19(int x,int y){static const B order[]={2,1,3,4,5,6,7,8,9,10,11,12};return order[(int)ab(ns(x,y,2,1)*24)%12];}

/* Java biome-specific staircase eligibility; roll occurs separately. */
static int surface_stair_rate(int x,int y){int b=surface_biome(x,y);double v=ab(ns(x,y,5,0)-ns(x,y,5,1)),m=ab(ab(ns(x,y,3,0)-ns(x,y,3,1))-ns(x,y,3,2));if(b==0&&v>.85&&m<.25)return 50;if(b==1&&v>.65&&m<.35)return 50;if(b==6&&climate(x,y,1)>.35)return 20;return 0;}
