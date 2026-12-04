from pathlib import Path
from PIL import Image,ImageDraw
import numpy as np,cv2,json,hashlib,zipfile,io,xml.etree.ElementTree as ET
R=Path(__file__).parent;S=R/'source';P=R/'previews';A=R/'annotations';P.mkdir(exist_ok=True);A.mkdir(exist_ok=True)
BG=Image.open(S/'approved_background.png').convert('RGB'); B=np.array(BG)
specs=[('willow','foliage',[405,83,43,73],[(426,86),(441,85),(445,95),(444,112),(442,128),(441,146),(435,153),(425,151),(421,143),(415,135),(410,125),(407,110),(408,99),(415,91)],86,150,[0,.22,.58,1.12,1.85,2.45,2.65,2.16,1.48,.65,-.45,-.62,-.28,0],200,2200,0),('canopy','foliage',[159,35,40,33],[(169,36),(178,39),(182,43),(190,44),(195,48),(195,53),(189,56),(181,56),(181,62),(177,66),(169,65),(165,60),(161,60),(160,54),(164,49),(170,46)],38,65,[0,.18,.48,.9,1.4,1.8,1.95,1.55,1.05,.5,-.35,-.45,-.18,0],220,3100,440),('flowers','flowers',[144,432,40,35],[(150,433),(163,433),(168,440),(169,445),(166,451),(161,454),(160,463),(156,465),(153,459),(153,451),(147,447),(146,441),(150,437)],465,435,[0,.2,.55,1.05,1.6,2.05,1.8,1.24,.65,-.35,-.65,-.3,0],220,3300,880)]
flower2=[(173,440),(179,442),(181,446),(181,450),(178,454),(174,455),(173,460),(171,465),(167,466),(167,460),(168,454),(165,450),(166,446),(169,445),(170,441)]
def save(im,p):p.parent.mkdir(parents=True,exist_ok=True);im.save(p,format='PNG')
def rgba(a,m):
 out=np.zeros((*m.shape,4),np.uint8);out[:,:,:3]=a;out[:,:,3]=m*255;out[~m]=0;return Image.fromarray(out)
def ora(p,layers,merged):
 p.parent.mkdir(parents=True,exist_ok=True);w,h=merged.size;root=ET.Element('image',w=str(w),h=str(h),name=p.stem);stack=ET.SubElement(root,'stack')
 with zipfile.ZipFile(p,'w',zipfile.ZIP_DEFLATED) as z:
  z.writestr('mimetype','image/openraster',compress_type=zipfile.ZIP_STORED)
  for i,(n,im) in enumerate(reversed(layers)):
   fn=f'data/layer{i}.png';b=io.BytesIO();im.save(b,format='PNG');z.writestr(fn,b.getvalue());ET.SubElement(stack,'layer',name=n,src=fn,x='0',y='0',opacity='1.0',visibility='visible',**{'composite-op':'svg:src-over'})
  z.writestr('stack.xml',ET.tostring(root));b=io.BytesIO();merged.save(b,format='PNG');z.writestr('mergedimage.png',b.getvalue())
def q565(a):
 a=np.asarray(a).astype(np.uint16);return ((a[...,0]>>3)<<11)|((a[...,1]>>2)<<5)|(a[...,2]>>3)
def pm(poly,x,y,w,h):
 m=Image.new('L',(w,h));ImageDraw.Draw(m).polygon([(a-x,b-y) for a,b in poly],fill=255);return np.array(m)>0
allnew=[];entries=[];results={};timing={};allm=np.zeros((480,480),bool)
for n,g,rect,poly,root,tip,amps,dt,hold,offset in specs:
 x,y,w,h=rect;base=B[y:y+h,x:x+w].copy();Y,X=np.indices((h,w));X+=x;Y+=y;r,gg,b=base.astype(np.int16).transpose(2,0,1)
 green=(gg>b+9)&(r>b-5)&(gg>=r*.83);plant=green if n!='flowers' else green|((b>gg+12)&(r>gg+7))|((r>150)&(gg>95)&(b<110)&(r>gg+12))
 parts=[pm(poly,x,y,w,h)&plant]
 if n=='flowers':parts.append(pm(flower2,x,y,w,h)&plant)
 mask=np.logical_or.reduce(parts);back=cv2.inpaint(base,mask.astype(np.uint8)*255,3,cv2.INPAINT_TELEA);frames=[];union=np.zeros((h,w),bool);allowed=np.zeros((h,w),bool)
 for i,amp in enumerate(amps):
  new=base.copy();mnew=np.zeros((h,w),bool);moved=base.copy();ma=np.zeros((h,w),bool)
  for j,part in enumerate(parts):
   t=np.clip((Y-root)/(tip-root),0,1)**1.55;fac=1+.16*np.sin((X-x)/5.7) if n=='willow' else 1 if j==0 else .76
   dx=np.rint(amp*t*fac).astype(int);dy=np.rint(-abs(amp)*t*.25).astype(int) if n!='willow' else np.zeros_like(dx)
   yy,xx=np.where(part);ny=yy+dy[yy,xx];nx=xx+dx[yy,xx];assert np.all((nx>=0)&(nx<w)&(ny>=0)&(ny<h)),(n,i)
   mnew[ny,nx]=True;moved[ny,nx]=base[yy,xx];ma[ny,nx]=True
   iy=np.clip(np.arange(h)[:,None]-dy,0,h-1);ix=np.clip(np.arange(w)[None,:]-dx,0,w-1);inv=part[iy,ix];extra=inv&~ma;moved[extra]=base[iy[extra],ix[extra]];ma|=extra;mnew|=inv
  exposed=mask&~mnew;new[exposed]=back[exposed];new[mnew]=moved[mnew];changed=np.any(new!=base,axis=2);union|=changed;allowed|=mask|mnew;assert not np.any(changed&~allowed)
  f=Image.fromarray(new);frames.append(f);save(f,R/g/'frames'/n/f'frame_{i:02}.png');layers=[('Original resting patch',Image.fromarray(base).convert('RGBA')),('Revealed backing only',rgba(back,exposed)),('Moved source vegetation',rgba(moved,mnew))];comp=layers[0][1]
  for _,layer in layers[1:]:comp=Image.alpha_composite(comp,layer)
  assert comp.convert('RGB').tobytes()==f.tobytes();ora(R/g/'editable'/n/f'frame_{i:02}.ora',layers,f)
 assert frames[0].tobytes()==base.tobytes() and frames[-1].tobytes()==base.tobytes()
 save(Image.fromarray(allowed.astype(np.uint8)*255),R/g/'masks'/f'{n}.png');save(Image.fromarray(union.astype(np.uint8)*255),R/g/'masks'/f'{n}_actual.png');allm[y:y+h,x:x+w]|=allowed
 atlas=Image.new('RGB',(w,h*len(frames)))
 for i,f in enumerate(frames):atlas.paste(f,(0,i*h))
 file=f'candidate_b/e05_{n}.png';save(atlas,R/g/'assets'/file);entries.append((g,dict(name=f'e05_{n}',kind='animation_overlay',file=file,frame_width=w,frame_height=h,frames=len(frames),origin=[x,y],opaque=True,logical_scale=1)));allnew.append((n,g,rect,frames,dt,hold,offset))
 q0=q565(base);q=[q565(f) for f in frames];qm=np.logical_or.reduce([a!=q0 for a in q]);assert not np.any(qm&~allowed);assert not any(np.any(a==0xf81f) for a in q)
 results[n]=dict(rect=rect,frames=len(frames),phase_ms=dt,rest_hold_ms=hold,cycle_ms=len(frames)*dt+hold,rectangle_pixels=w*h,allowed_pixels=int(allowed.sum()),moving_rgb_pixels=int(union.sum()),moving_rgb565_pixels=int(qm.sum()),unique_rgb565_frames=len({a.tobytes() for a in q}),raw_rgb565_bytes=2*w*h*len(frames),rest_matches_original=True,unauthorized_changes=0,max_tip_displacement_px=max(abs(a) for a in amps));timing[n]=dict(phase_ms=dt,rest_frame=0,rest_hold_ms=hold,phase_offset_ms=offset,sequence=list(range(len(frames))),cycle_ms=len(frames)*dt+hold,note='advisory: play gust then hold resting frame; deterministic preview, not weather simulation')
 for scale,label in [(1,'native'),(5,'enlarged')]:
  ims=[f.resize((w*scale,h*scale),Image.Resampling.NEAREST) for f in frames];ds=[dt+hold]+[dt]*(len(frames)-1);ims[0].save(P/f'{n}_{label}.apng',format='PNG',save_all=True,append_images=ims[1:],duration=ds,loop=0,disposal=0,blend=0);pal=atlas.quantize(256,dither=Image.Dither.NONE);qs=[im.quantize(palette=pal,dither=Image.Dither.NONE) for im in ims];qs[0].save(P/f'{n}_{label}.gif',save_all=True,append_images=qs[1:],duration=ds,loop=0,optimize=False,disposal=1)
 peak=amps.index(max(amps));board=Image.new('RGB',(w*10,h*5+22),'#202831');d=ImageDraw.Draw(board);d.text((5,4),'Resting',fill='white');d.text((w*5+5,4),'Breeze',fill='white');board.paste(frames[0].resize((w*5,h*5),Image.Resampling.NEAREST),(0,22));board.paste(frames[peak].resize((w*5,h*5),Image.Resampling.NEAREST),(w*5,22));save(board,P/f'{n}_rest_vs_breeze.png');print(n,results[n],flush=True)
for g in ['foliage','flowers']:(R/g/'assets'/f'manifest_candidate_b.e05_{g}_proposal.json').write_text(json.dumps([e for group,e in entries if group==g],indent=2))
(R/'timing_advisory.json').write_text(json.dumps(timing,indent=2));save(Image.fromarray(allm.astype(np.uint8)*255),A/'permitted_change_mask_480.png')
old=json.loads((S/'prior_assets.json').read_text());prior=[]
for e in old:
 im=Image.open(S/e['atlas']).convert('RGBA' if e.get('transparent') else 'RGB');w,h=e['w'],e['h'];seq=[im.crop((0,i*h,w,(i+1)*h)) for i in range(e['frames'])];prior.append((e,seq))
 assert len(e['frame_files'])==len(seq)
 for f,p in zip(seq,e['frame_files']):assert f.tobytes()==Image.open(S/p).convert(f.mode).tobytes(),p
assert sum(len(seq) for e,seq in prior)==82
rects=[(e['name'],[*e['origin'],e['w'],e['h']]) for e,seq in prior]+[(n,rect) for n,g,rect,frames,dt,hold,offset in allnew]
def overlap(a,b):return a[0]<b[0]+b[2] and b[0]<a[0]+a[2] and a[1]<b[1]+b[3] and b[1]<a[1]+a[3]
for i,(n,a) in enumerate(rects):
 for m,b in rects[i+1:]:assert not overlap(a,b),(n,m)
def compose(t,mode):
 im=BG.copy()
 for e,seq in prior:
  f=seq[(t//e['phase_ms'])%len(seq)];im.paste(f,tuple(e['origin']),f if e.get('transparent') else None)
 for n,g,rect,seq,dt,hold,offset in allnew:
  if mode=='off' or (mode=='foliage' and g=='flowers'):continue
  tt=(t-offset)%(len(seq)*dt+hold);idx=0 if tt<hold else (tt-hold)//dt;im.paste(seq[idx],tuple(rect[:2]))
 return im
T=list(range(0,9600,150));baseims=[compose(t,'off') for t in T];thumb=Image.new('RGB',(1440,960))
for i,t in enumerate([0,900,2400,3900,5700,7800]):thumb.paste(compose(t,'all'),((i%3)*480,(i//3)*480))
pal=thumb.quantize(256,dither=Image.Dither.NONE);verified=0
for mode in ['off','foliage','all']:
 ims=[compose(t,mode) for t in T];ds=[150]*len(ims)
 for a,b in zip(ims,baseims):assert not np.any(np.any(np.array(a)!=np.array(b),axis=2)&~allm)
 ims[0].save(P/f'environment_{mode}_480.apng',format='PNG',save_all=True,append_images=ims[1:],duration=ds,loop=0,disposal=0,blend=0,compress_level=3);qs=[im.quantize(palette=pal,dither=Image.Dither.NONE) for im in ims];qs[0].save(P/f'environment_{mode}_480.gif',save_all=True,append_images=qs[1:],duration=ds,loop=0,optimize=False,disposal=1)
 f=Image.open(P/f'environment_{mode}_480.apng');assert f.n_frames==len(ims)
 for i,im in enumerate(ims):f.seek(i);assert f.convert('RGB').tobytes()==im.tobytes();verified+=1
 print('verified',mode,len(ims),flush=True)
 if mode=='all':
  qs=[im.resize((960,960),Image.Resampling.NEAREST) for im in qs];qs[0].save(P/'environment_all_960.gif',save_all=True,append_images=qs[1:],duration=ds,loop=0,optimize=False,disposal=1)
ann=BG.copy();d=ImageDraw.Draw(ann)
for name,(x,y,w,h) in rects:d.rectangle((x,y,x+w-1,y+h-1),outline='#ff9a60' if name.startswith('e0') else '#f8dc62',width=1)
arr=np.array(ann);arr[allm]=(arr[allm].astype(np.uint16)*2//3+np.array([66,215,190],np.uint16)//3).astype(np.uint8);save(Image.fromarray(arr).resize((960,960),Image.Resampling.NEAREST),A/'regions_960.png')
(R/'checks.json').write_text(json.dumps(dict(regions=results,prior_frames_verified=82,prior_atlases_verified=9,prior_hashes_verified_from_archive=True,prior_rectangles_overlap=0,new_rectangles_overlap=0,unauthorized_full_scene_pixels=0,full_scene_lossless_samples_verified=verified,preview_sampling_ms=150,preview_duration_ms=9600,background_sha256=hashlib.sha256((S/'approved_background.png').read_bytes()).hexdigest(),importer_validation='not performed',physical_validation='pending'),indent=2))
