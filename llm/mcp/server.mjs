import {readFile} from "node:fs/promises";
import express from "express";
import {z} from "zod";
import {McpServer} from "@modelcontextprotocol/sdk/server/mcp.js";
import {StreamableHTTPServerTransport} from "@modelcontextprotocol/sdk/server/streamableHttp.js";
import {registerAppTool,registerAppResource,RESOURCE_MIME_TYPE} from "@modelcontextprotocol/ext-apps/server";
import {defaultMaze} from "../example.mjs";

const uri="ui://raith/maze.html";
const html=await readFile(new URL("./dist/index.html",import.meta.url),"utf8");
const mazeSchema=z.array(z.string().regex(/^[#. ]{20}$/)).length(11);
function createServer(){
    const server=new McpServer({name:"RAITH LLM",version:"0.1.0"});
    registerAppResource(server,"raith-display",uri,{mimeType:RESOURCE_MIME_TYPE},async()=>({
        contents:[{uri,mimeType:RESOURCE_MIME_TYPE,text:html,_meta:{ui:{csp:{connectDomains:[],resourceDomains:[]}}}}]
    }));
    registerAppTool(server,"raith_maze",{
        title:"RAITH interactive maze",
        description:"Render a playable maze on the real RAITH WASM framebuffer. Generate 11 rows of exactly 20 ASCII characters (# wall, . collectible, space empty); outer border must be walls and cell (1,1) open. Omit maze for the default example. This tool does not execute JavaScript supplied by the model.",
        inputSchema:{maze:mazeSchema.optional()},
        annotations:{readOnlyHint:true,destructiveHint:false,openWorldHint:false},
        _meta:{ui:{resourceUri:uri}}
    },async({maze=defaultMaze})=>{
        if(maze[1][1]==="#"||maze.some((row,y)=>row[0]!=="#"||row[19]!=="#"||((y===0||y===10)&&row.includes(".")||((y===0||y===10)&&row.includes(" "))))){
            return {isError:true,content:[{type:"text",text:"Maze needs a closed wall border and open starting cell (1,1)."}]};
        }
        return {content:[{type:"text",text:"RAITH interactive maze ready."}],structuredContent:{maze}};
    });
    registerAppTool(server,"raith_crown",{
        title:"RAITH animated KEHMRA crown",description:"Render the original KEHMRA crown on the real RAITH RGB565 WASM framebuffer. Interactive arrow keys and touch. No model-supplied executable code.",inputSchema:{},annotations:{readOnlyHint:true,destructiveHint:false,openWorldHint:false},_meta:{ui:{resourceUri:uri}}
    },async()=>({content:[{type:"text",text:"RAITH crown scene ready; rendering requires a compatible WASM host."}],structuredContent:{scene:"crown"}}));
    return server;
}
const http=express();
http.use(express.json({limit:"32kb"}));
http.post("/mcp",async(req,res)=>{
    const server=createServer();
    const transport=new StreamableHTTPServerTransport({sessionIdGenerator:undefined});
    res.on("close",()=>{transport.close().catch(()=>{});server.close().catch(()=>{});});
    try{await server.connect(transport);await transport.handleRequest(req,res,req.body);}
    catch(error){console.error(error);if(!res.headersSent)res.status(500).json({jsonrpc:"2.0",error:{code:-32603,message:"RAITH MCP error"},id:null});}
});
http.all("/mcp",(_req,res)=>res.status(405).end());
const port=Number(process.env.PORT||3001);
http.listen(port,"127.0.0.1",()=>console.log("RAITH MCP listening on http://127.0.0.1:"+port+"/mcp"));
