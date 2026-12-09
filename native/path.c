#include "path.h"
#include <limits.h>
#include <stdlib.h>
#include <string.h>
typedef struct {int parent,cost,score,position;unsigned char state;} Node;
struct ZCPathfinder {int width,height,count,size;Node *nodes;int *heap;};
ZCPathfinder *zc_path_create(int width,int height)
{
    if(width<1||height<1||width>40000||height>40000||width>40000/height)return NULL;
    ZCPathfinder *p=calloc(1,sizeof *p);if(!p)return NULL;
    p->width=width;p->height=height;p->count=width*height;
    p->nodes=calloc(p->count,sizeof *p->nodes);p->heap=malloc(p->count*sizeof *p->heap);
    if(!p->nodes||!p->heap){zc_path_destroy(p);return NULL;}return p;
}
void zc_path_destroy(ZCPathfinder *p)
{
    if(p){free(p->nodes);free(p->heap);free(p);}
}
static void swap(ZCPathfinder *p,int a,int b)
{
    int n=p->heap[a];p->heap[a]=p->heap[b];p->heap[b]=n;
    p->nodes[p->heap[a]].position=a;p->nodes[p->heap[b]].position=b;
}
static void up(ZCPathfinder *p,int i)
{
    while(i>0){int parent=(i-1)/2;
        if(p->nodes[p->heap[i]].score>=p->nodes[p->heap[parent]].score)break;
        swap(p,i,parent);i=parent;
    }
}
static int pop(ZCPathfinder *p)
{
    int result=p->heap[0];p->size--;
    if(p->size){p->heap[0]=p->heap[p->size];p->nodes[p->heap[0]].position=0;
        int i=0;
        for(;;){int left=i*2+1,right=left+1;if(left>=p->size)break;
            int child=left;
            if(right<p->size&&p->nodes[p->heap[right]].score<=p->nodes[p->heap[left]].score)child=right;
            if(p->nodes[p->heap[i]].score<=p->nodes[p->heap[child]].score)break;
            swap(p,i,child);i=child;
        }
    }
    return result;
}
int zc_path_find(ZCPathfinder *p,int sx,int sy,int tx,int ty,
                 ZCPathPassable passable,void *context,uint32_t *cells,int capacity)
{
    if(!p||!passable||capacity<0||(!cells&&capacity)||sx<0||sy<0||tx<0||ty<0||
       sx>=p->width||tx>=p->width||sy>=p->height||ty>=p->height)return -1;
    memset(p->nodes,0,p->count*sizeof *p->nodes);p->size=1;
    int start=sy*p->width+sx,target=ty*p->width+tx;
    p->heap[0]=start;p->nodes[start].state=1;p->nodes[start].parent=-1;
    while(p->size){
        int current=pop(p);Node *node=&p->nodes[current];node->state=2;
        if(current==target){
            int length=0;
            for(int n=target;n!=start;n=p->nodes[n].parent)length++;
            if(length>capacity)return -2;
            int i=0;for(int n=target;n!=start;n=p->nodes[n].parent)cells[i++]=(uint32_t)n;
            return length;
        }
        int x=current%p->width,y=current/p->width;
        const int dx[]={1,-1,0,0},dy[]={0,0,1,-1};
        for(int d=0;d<4;d++){
            int nx=x+dx[d],ny=y+dy[d];
            if(nx<0||ny<0||nx>=p->width||ny>=p->height||!passable(nx,ny,context))continue;
            int index=ny*p->width+nx;Node *next=&p->nodes[index];int cost=node->cost+1;
            if(next->state==2||(next->state==1&&cost>=next->cost))continue;
            next->cost=cost;next->score=cost+abs(nx-tx)+abs(ny-ty);next->parent=current;
            if(!next->state){next->state=1;next->position=p->size;p->heap[p->size++]=index;}
            up(p,next->position);
        }
    }
    return 0;
}
