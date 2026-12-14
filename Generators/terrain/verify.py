"""Run with ordinary Python 3.10+. Reads no network data; writes only 基准/核验."""
from __future__ import annotations
from pathlib import Path
from math import dist, isfinite, hypot, sin, cos, tau, degrees, asin
import json, sys, time

from worldkit import (ROOT,WORLD,STUDY,GEO,TOL,SPAN,load,save_json,origin,sector_of,tile_of,
                      unique_samples,angle_xy,poly_inside,to_world,to_local,locate_on_route,
                      length,seed)
from terrain import (DATA,CONTROL,SITES,height,edge_vertices,stitch_strip,SAMPLES,
                     CX,CY,WATER,IX,IY,IZ,RX,RY)


def require(condition, why):
    if not condition:raise ValueError(why)


def near(a,b,epsilon=.000001):
    return abs(a-b)<=epsilon


def vector(v,n=3):
    return isinstance(v,(tuple,list)) and len(v)==n and all(type(x) in (float,int) and isfinite(x) for x in v)


def validate_manifest(spec):
    require(spec["schema"]==WORLD["version"],"版本号没有对齐")
    require(spec["unit"]=="m","交接数量单位必须是米")
    require(spec["domain"] in {r['id'] for r in WORLD["domains"]},"空间域未登记")
    require(spec["id"] and spec["site"],"缺少资产或场地标识")
    require(vector(spec["root_scale"]) and all(near(s,1,TOL["scale"]) for s in spec["root_scale"]),"根节点存在缩放")
    require(vector(spec["anchor_m"]) and isfinite(spec["yaw_deg"]),"定位信息不完整")
    front=spec['front_local']
    require(vector(front) and near(hypot(*front),1.) and near(front[2],0.),"正面需为局部空间的水平单位向量")
    if spec["domain"]=="surface" and spec["stage"]=="example" and spec["id"]==STUDY["id"]:
        require(dist(spec["anchor_m"],SITES["hakurei"])<=TOL["join_m"],"横评样例与对应测试位置不符")
    for key in ("footprint_xy_m","foundation_clear_xy_m"):
        pts=spec[key]
        require(len(pts)>=3 and all(vector(p,2) for p in pts),"占地轮廓应为二维顶点")
        links=list(zip(pts,pts[1:]+pts[:1]))
        require(all(dist(a,b)>0 for a,b in links),"轮廓有零长边")
        require(sum(a[0]*b[1]-a[1]*b[0] for a,b in links)>.00001,"占地轮廓应按逆时针绘制")
    hull=spec["foundation_clear_xy_m"]
    require(all(poly_inside(p,hull+[hull[0]]) for p in spec["footprint_xy_m"]),"基础净空未完整包住占地")
    anchors={p['id']:p for p in spec["sockets"]}
    require(anchors and len(anchors)==len(spec["sockets"]),"接点标识重复或为空")
    world_points={}
    for k,s in anchors.items():
        require(vector(s["local_m"]) and vector(s["normal"]),"无效接点")
        require(near(hypot(*s["normal"]),1),"接点朝向未归一")
        require(vector(s["clear_m"],2) and min(s["clear_m"])>0,"净宽或净高无效")
        if s["kind"]=="threshold":
            require(near(s["local_m"][2],spec["floor_local_z_m"],TOL["threshold_m"]),"门槛不在完成面")
            if not spec.get("exceptions"):
                require(s["clear_m"][0]>=2*WORLD["body"]["walk_test"]["radius_m"] and
                        s["clear_m"][1]>=WORLD["body"]["walk_test"]["height_m"],"人形无法通过且没有例外记录")
        pw=to_world(s["local_m"],spec["anchor_m"],spec["yaw_deg"])
        require(dist(to_local(pw,spec["anchor_m"],spec["yaw_deg"]),s["local_m"])<1e-7,"坐标变换误差")
        if s["kind"]=="ground" and spec['stage']=="example" and spec['id']==STUDY['id']:
            require(near(height(*pw[:2]),pw[2],TOL['threshold_m']),"接地点与样板地表不相交")
        world_points[k]=[round(m,5) for m in pw]
    if spec.get('stairs'):
        st=spec["stairs"]
        bottom,top=[anchors[st[k]]["local_m"] for k in ("from","to")]
        require(type(st['risers']) is int and st['risers']>0 and min(st[k] for k in ['rise_m','run_m','width_m'])>0,"台阶参数不合法")
        require(near(top[2]-bottom[2],st['risers']*st['rise_m'],TOL['join_m']),"台阶高差不闭合")
        require(dist(bottom[:2],top[:2])+TOL['join_m']>=st['risers']*st['run_m'],"台阶进深超出预留")
    require(spec["sources"] and spec["design_decisions"],"缺少来源和补设定")
    return world_points


def check_geography():
    lo,so,hi,no=GEO["extent_m"]
    require(len(SITES)==len(DATA['sites']),"地点 id 重复")
    require(all(s["zone"] in GEO["zones"] and lo<=s["xyz"][0]<hi and so<=s["xyz"][1]<no
                for s in DATA["sites"]),"坐标越界或分区未定义")
    require(SITES["village"]==[0,0,0],"世界原点移动")
    angle=angle_xy(SITES["lost"],SITES["youkai"],SITES["village"])
    require(angle>=160,"竹林与山的方位关系未满足")
    require(SITES["hakurei"][0]==max(p[0] for p in SITES.values()),"本版神社应在东侧")
    require(SITES['moriya'][2]>SITES['wind'][2]>WATER,"高山湖与山脚湖混淆")
    require(SITES['mist'][2]==GEO['lake']['water_z'],"湖面高程冲突")
    require(height(CX,CY)<WATER and IZ>WATER,"湖底、湖面或岛屿高度错误")
    require(all(poly_inside((IX+RX*cos(i*tau/128),IY+RY*sin(i*tau/128)),DATA["waterline"])
                for i in range(128)),"红魔馆岛未被水面包围")
    routes={r["id"]:r for r in DATA['routes']}
    require(len(routes)==len(DATA['routes']),"路线编号重复")
    for path in routes.values():
        p=path["points"]
        require(len(p)>1 and all(vector(v) for v in p),"路线包含空点")
        require(all(dist(a,b)>0 for a,b in zip(p,p[1:])),"路线有重复的相邻点")
        require(near(length(p),path["distance_m"],.001),"路径总长不匹配")
        require(dist(locate_on_route(path,path["distance_m"]),p[-1])<.001,"终点桩号不匹配")
    w=routes["loop"]
    require(w["points"][0]==w["points"][-1],"湖畔步道未闭合")
    require(near(w["distance_m"],GEO["lake"]["walk_m"],.01) and w['minutes']['slow']<60,"湖畔步行时长超标")
    require(all(z>WATER and not poly_inside((x,y),DATA["waterline"]) for x,y,z in w['points']),"湖畔步道落水")
    water_error=max(abs(height(x,y)-z) for x,y,z in DATA["waterline"])
    edge_error=max(abs(height(x,y)-z) for x,y,z in w['points'])
    require(max(water_error,edge_error)<TOL['join_m'],"岸线高程错误")
    river=routes[GEO["river"]["id"]]["points"]
    require(all(a[2]>=b[2] for a,b in zip(river,river[1:])) and river[-1] in DATA['waterline'],"河道控制线逆坡或未接湖")
    require(max(abs(height(x,y)-z) for x,y,z in CONTROL if (x,y)!=(CX,CY))<.001,"地形偏离场地控制点")
    return {"sites":len(SITES),"walk_routes":len(routes)-1,"bamboo_to_mountain_deg":round(angle,6),
            "shore_max_error_mm":round(water_error*1000,5),"loop_max_error_mm":round(edge_error*1000,5),
            "walk_m":w["distance_m"],"minutes":w['minutes'],"river_drop_m":river[0][2]-river[-1][2]}


def check_edges():
    worst=worst_n=0
    pairs,points=0,0
    for site in ("village","hakurei","magic","lost","mist","genbu","youkai","scarlet"):
        i,j=tile_of(*SITES[site][:2])
        for u,v,a,b in [(1,0,'E','W'),(0,1,'N','S')]:
            for s1,s2 in [(4,4),(.5,1),(1,2),(4,2),(8,4),(8,16),(.5,.5)]:
                left=list(edge_vertices(i,j,a,s1,s2))
                # Discard cached height data to simulate a truly separate tile job.
                height.cache_clear()
                right=list(edge_vertices(i+u,j+v,b,s2,s1))
                require(len(left)==len(right)==round(SPAN/max(s1,s2))+1,"异级边缘分段数不一致")
                pairs+=1
                for (pos,n),(pos2,n2) in zip(left,right):
                    points+=1
                    worst=max(worst,dist(pos,pos2))
                    worst_n=max(worst_n,degrees(2*asin(min(1.,.5*dist(n,n2)))))
    require(worst<=TOL["join_m"] and worst_n<=TOL["normal_deg"],"边缘不连续")
    triangles=0
    for sa in SAMPLES:
        for sb in SAMPLES:
            na,nb=round(SPAN/sa),round(SPAN/sb)
            ixs=list(range(na+1));oxs=list(range(na+1,na+nb+2))
            v=[(k*sa,0) for k in range(na+1)]+[(k*sb,1) for k in range(nb+1)]
            tri=list(stitch_strip(ixs,oxs))
            area=0.
            for ia,ib,ic in tri:
                a,b,c=v[ia],v[ib],v[ic]
                ar=.5*((b[0]-a[0])*(c[1]-a[1])-(c[0]-a[0])*(b[1]-a[1]))
                require(ar>0,"过渡三角形倒置")
                area+=ar
            require(len(tri)==na+nb and near(area,SPAN),"过渡带有孔洞")
            triangles+=len(tri)
    return dict(edge_pairs=pairs,compared_points=points,max_error_mm=worst*1000,
                max_normal_deg=worst_n,strip_tests=len(SAMPLES)**2,strip_triangles=triangles)


def check_coordinate_convention():
    require(tile_of(-.001,-256)==(-1,-1) and tile_of(0,256)==(0,1) and
            sector_of(-1,-8)==(-1,-1),"负坐标或边界分配错误")
    require(dist(to_world((0,-1,0),(1,2,3),90),(2,2,3))<.00001,"旋转符号错误")
    require(seed('a',10)!=seed('a1',0) and seed('x')==seed('x'),"种子错误")
    cells=[(-1,-1),(-1,0),(0,-1),(0,0)]
    samples=[v for i,j in cells for v in unique_samples(i,j,"sugi",pitch=7)]
    repeated=[v for i,j in reversed(cells) for v in unique_samples(i,j,"sugi",pitch=7)]
    require(len({k for k,x,y in samples})==len(samples) and sorted(samples)==sorted(repeated),"跨块重复或依赖构建次序")
    # The complete 7 m lattice inside the tested square can never lose a candidate.
    require(len(samples)>=(2*(SPAN//7))**2,"存在缺失的候选点")
    return dict(candidate_count=len(samples),duplicate_roots=0,negative_coordinates=True)


def check_study():
    s=STUDY
    a=WORLD['architecture']
    require(s['module']==a['japanese_module_m'] and near(s['module']*4,s['wall_width']),"柱距不符")
    require(s['reference_person']['height']==WORLD["body"]["reference_height_m"],"人物身高错误")
    require(s['reference_person']['eye']==WORLD["body"]["eye_m"],"目高错误")
    require(near(s['steps']['count']*s['steps']['rise'],s['veranda_top_z']),"台阶与缘廊不闭合")
    require(s['offering_box']['bottom_center'][2]==s['veranda_top_z'],"箱体不落地")
    require(all(c['from'][2]==WORLD["body"]["eye_m"] and c['ratio']==WORLD['submission']['aspect']
                for c in s['cameras'].values()),"试景相机不符")
    spec=load("交接样例.json")
    require(near(spec['sockets'][1]['local_m'][1]+spec['stairs']['risers']*spec['stairs']['run_m'],
                 s['veranda_front_y']),"庭院接点位置未对齐")
    return validate_manifest(spec)


def run():
    status={"version":WORLD["version"],"state":WORLD["state"],
            "coordinates":check_coordinate_convention(),"sockets_m":check_study(),
            "geography":check_geography(),"mesh_edges":check_edges(),"pass":True}
    save_json(ROOT/'核验/地理数据.json',DATA)
    save_json(ROOT/'核验/标准实测.json',status)
    print(json.dumps(status,ensure_ascii=False,indent=2))


if __name__=="__main__":
    if sys.argv[1:]:
        for file in sys.argv[1:]:
            print(file,validate_manifest(json.loads(Path(file).read_text(encoding='utf-8-sig'))))
    else:run()
