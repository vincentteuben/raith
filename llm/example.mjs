// A small interactive reference application using only the RAITH core.
import {Keys,rgb} from "./runtime.mjs";
export const defaultMaze=[
"####################",
"#..................#",
"#.####.######.####.#",
"#..................#",
"#.####.##..##.####.#",
"#......##..##......#",
"#.####.######.####.#",
"#..................#",
"#.####.######.####.#",
"#..................#",
"####################"];
export function createMaze(maze=defaultMaze){
let x=1,y=1,score=0,elapsed=0,board;
const cell=36,ox=40,oy=42;
return {
 init(){x=1;y=1;score=0;elapsed=0;board=maze.map(row=>row.split(""));board[y][x]=" ";},
 frame(gpu,dt){
    elapsed+=dt;
    let k=gpu.keys(),touch=gpu.contacts()[0];
    if(touch){const dx=touch.x-(ox+(x+.5)*cell),dy=touch.y-(oy+(y+.5)*cell);k=Math.abs(dx)>Math.abs(dy)?(dx<0?Keys.LEFT:Keys.RIGHT):(dy<0?Keys.UP:Keys.DOWN);}
    if(elapsed>=.13&&k){
        elapsed=0;
        const dx=k&Keys.LEFT?-1:k&Keys.RIGHT?1:0,dy=dx?0:k&Keys.UP?-1:k&Keys.DOWN?1:0;
        if(board[y+dy]?.[x+dx]&&board[y+dy][x+dx]!=="#"){x+=dx;y+=dy;if(board[y][x]==="."){score++;board[y][x]=" ";}}
    }
    gpu.clear(rgb(5,8,24));
    for(let j=0;j<board.length;j++)for(let i=0;i<board[j].length;i++){
        const c=board[j][i],px=ox+i*cell,py=oy+j*cell;
        if(c==="#")gpu.rect(px+1,py+1,cell-2,cell-2,rgb(30,65,215));
        if(c===".")gpu.rect(px+16,py+16,4,4,rgb(255,230,180));
    }
    gpu.rect(ox+x*cell+5,oy+y*cell+5,cell-10,cell-10,rgb(255,220,0));
    gpu.rect(40,12,Math.min(720,score*5),8,rgb(255,220,0));
    if(gpu.graphics)gpu.vectorText(40,38,"RAITH LLM",24,0xffffffff);
 }
};
}
export default createMaze();
