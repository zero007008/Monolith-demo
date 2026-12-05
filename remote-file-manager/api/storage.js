import { S3Client, ListObjectsV2Command, PutObjectCommand, GetObjectCommand, DeleteObjectCommand } from "@aws-sdk/client-s3";
import { getSignedUrl } from "@aws-sdk/s3-request-presigner";
import { validSession, json } from "../lib/auth.js";
function client() {
  const {R2_ACCOUNT_ID,R2_ACCESS_KEY_ID,R2_SECRET_ACCESS_KEY,R2_BUCKET_NAME} = process.env;
  if (!R2_ACCOUNT_ID || !R2_ACCESS_KEY_ID || !R2_SECRET_ACCESS_KEY || !R2_BUCKET_NAME) return null;
  return {s3:new S3Client({region:"auto",endpoint:`https://${R2_ACCOUNT_ID}.r2.cloudflarestorage.com`,credentials:{accessKeyId:R2_ACCESS_KEY_ID,secretAccessKey:R2_SECRET_ACCESS_KEY}}),bucket:R2_BUCKET_NAME};
}
export default async function handler(req) {
  if (!validSession(req)) return json({error:"Unauthorized"},401);
  const cfg=client(); if(!cfg) return json({error:"R2 is not configured yet. Enable R2 and add the bucket credentials."},503);
  try {
    if(req.method==="GET") {
      const prefix=new URL(req.url).searchParams.get("prefix")||"";
      const out=await cfg.s3.send(new ListObjectsV2Command({Bucket:cfg.bucket,Prefix:prefix,MaxKeys:1000}));
      return json({files:(out.Contents||[]).map(o=>({key:o.Key,size:o.Size,lastModified:o.LastModified?.toISOString()||null})),truncated:!!out.IsTruncated});
    }
    const body=await req.json();
    if(req.method==="POST" && body.action==="upload-url") {
      const key=String(body.key||"").replace(/^\/+/, "");
      if(!key || key.includes("..") || key.length>900) return json({error:"Invalid file name"},400);
      const command=new PutObjectCommand({Bucket:cfg.bucket,Key:key,ContentType:String(body.contentType||"application/octet-stream").slice(0,150)});
      return json({url:await getSignedUrl(cfg.s3,command,{expiresIn:300}),key,expiresIn:300});
    }
    if(req.method==="POST" && body.action==="download-url") {
      const key=String(body.key||"");
      if(!key || key.includes("..")) return json({error:"Invalid file key"},400);
      const command=new GetObjectCommand({Bucket:cfg.bucket,Key:key});
      return json({url:await getSignedUrl(cfg.s3,command,{expiresIn:300}),expiresIn:300});
    }
    if(req.method==="DELETE") {
      const key=String(body.key||"");
      if(!key || key.includes("..")) return json({error:"Invalid file key"},400);
      await cfg.s3.send(new DeleteObjectCommand({Bucket:cfg.bucket,Key:key}));
      return json({ok:true});
    }
    return json({error:"Method not allowed"},405);
  } catch(e) { return json({error:"Storage operation failed",detail:String(e?.name||"Error")},500); }
}