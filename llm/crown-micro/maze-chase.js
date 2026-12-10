// BEGIN APPLICATION: reference maze chase, replace this block for new apps.
const maze=[
"###################",
"#........#........#",
"#.###.##.#.##.###.#",
"#.................#",
"#.##.#.#####.#.##.#",
"#....#...#...#....#",
"####.###.#.###.####",
"#.................#",
"#.##.#.#####.#.##.#",
"#....#.......#....#",
"#.######.#.######.#",
"#.................#",
"###################"
];
const tile=32,ox=96,oy=16,dirs=[[-1,0],[1,0],[0,-1],[0,1]];
let pellets,player,ghosts,score,state,dir,wanted,elapsed,steps,lastReset;
function reset(){
 pellets=new Set();maze.forEach((r,y)=>[...r].forEach((v,x)=>{if(v===".")pellets.add(y*19+x)}));
 player={x:1,y:1};ghosts=[{x:17,y:11},{x:9,y:7}];score=0;state="PLAY";dir=wanted=-1;elapsed=steps=0;pellets.delete(20);
}
function can(p,d){return d>=0&&maze[p.y+dirs[d][1]]?.[p.x+dirs[d][0]]==="."}
function move(p,d){if(can(p,d)){p.x+=dirs[d][0];p.y+=dirs[d][1];return true}return false}
function collide(){return ghosts.some(q=>q.x===player.x&&q.y===player.y)}
function disk(g,x,y,r,color,mouth=-1){
 for(let dy=-r;dy<=r;dy++)for(let dx=-r;dx<=r;dx++){
 if(dx*dx+dy*dy>r*r)continue;
 if(mouth>=0){const [vx,vy]=dirs[mouth],forward=dx*vx+dy*vy,side=Math.abs(dx*vy-dy*vx);if(forward>0&&side*2<forward)continue}
 g.pixel(x+dx,y+dy,color);
 }
}
function draw(g){
 g.clear(0);const blue=g.rgb(30,75,240),yellow=g.rgb(255,230,0),white=0xffff;
 for(let y=0;y<maze.length;y++)for(let x=0;x<19;x++){
 const X=ox+x*tile,Y=oy+y*tile;
 if(maze[y][x]==="#")g.rect(X+2,Y+2,tile-4,tile-4,blue);
 else if(pellets.has(y*19+x))g.rect(X+14,Y+14,4,4,white);
 }
 disk(g,ox+player.x*tile+16,oy+player.y*tile+16,12,yellow,steps%2?dir:-1);
 ghosts.forEach((q,i)=>{const X=ox+q.x*tile+16,Y=oy+q.y*tile+16,col=i?g.rgb(255,100,180):g.rgb(255,50,45);disk(g,X,Y-3,11,col);g.rect(X-11,Y-3,23,14,col);g.rect(X-7,Y-5,5,6,white);g.rect(X+3,Y-5,5,6,white)});
 // HUD uses GPU rectangles; textual status is separate from the framebuffer.
 g.rect(96,448,608,12,blue);g.rect(96,448,Math.floor(608*score/Math.max(1,score+pellets.size)),12,yellow);
 if(state!=="PLAY")g.rect(16,448,50,12,state==="WIN"?g.rgb(0,255,0):g.rgb(255,0,0));
}
const app={
 init(){reset();lastReset=false},
 frame(g,dt){
 const k=g.keys(),p=g.contacts()[0],restart=!!(k&48);
 if(restart&&!lastReset)reset();lastReset=restart;
 for(let i=0;i<4;i++)if(k&(1<<i))wanted=i;
 if(p){const dx=p.x-(ox+player.x*tile+16),dy=p.y-(oy+player.y*tile+16);if(Math.max(Math.abs(dx),Math.abs(dy))>12)wanted=Math.abs(dx)>Math.abs(dy)?(dx<0?0:1):(dy<0?2:3)}
 elapsed+=dt;
 while(state==="PLAY"&&elapsed>=.15){elapsed-=.15;steps++;
 if(can(player,wanted))dir=wanted;move(player,dir);
 if(pellets.delete(player.y*19+player.x))score++;
 if(collide()){state="LOSE";break}
 if(!pellets.size){state="WIN";break}
 if(steps%3===0)ghosts.forEach(q=>{const options=[0,1,2,3].filter(d=>can(q,d));options.sort((a,b)=>{const dist=d=>Math.abs(q.x+dirs[d][0]-player.x)+Math.abs(q.y+dirs[d][1]-player.y);return dist(a)-dist(b)});if(options.length)move(q,options[0])});
 if(collide())state="LOSE";
 }
 draw(g);
 },
 status(){return "MAZE CHASE | Score: "+score+" | "+state+" | Arrows / touch; Space or Enter restarts"}
};
// END APPLICATION
