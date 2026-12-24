// SPDX-License-Identifier: GPL-3.0-only
// ray-marched cutaway of a particulate filter: the empty filter, and where and how brightly its channels can glow
// rustc -O filter.rs && ./filter 720 300 4 22 19 2.98 -0.06 out && python pack.py out 720 300
use std::{env, fs, thread};
type V = [f32; 3];
fn add(a: V, b: V) -> V { [a[0]+b[0], a[1]+b[1], a[2]+b[2]] }
fn mul(a: V, k: f32) -> V { [a[0]*k, a[1]*k, a[2]*k] }
fn dot(a: V, b: V) -> f32 { a[0]*b[0]+a[1]*b[1]+a[2]*b[2] }
fn norm(a: V) -> V { mul(a, 1.0/dot(a, a).sqrt()) }
fn cross(a: V, b: V) -> V { [a[1]*b[2]-a[2]*b[1], a[2]*b[0]-a[0]*b[2], a[0]*b[1]-a[1]*b[0]] }
fn smooth(a: f32, b: f32, x: f32) -> f32 { let t = ((x-a)/(b-a)).clamp(0.0, 1.0); t*t*(3.0-2.0*t) }
fn mixv(a: V, b: V, t: f32) -> V { add(mul(a, 1.0-t), mul(b, t)) }

const BODY: f32 = 1.75; const CONE: f32 = 0.85; const PIPE: f32 = 0.40; const END: f32 = 3.25;
const CUT0: f32 = -1.50; const CUT1: f32 = 1.42; const SUB: f32 = 1.55; const CORE: f32 = 0.90; const PITCH: f32 = 0.15;

fn profile(x: f32) -> f32 {
    let a = x.abs();
    let mut r = 1.0 - (1.0-PIPE) * smooth(BODY, BODY+CONE, a);
    r += 0.055 * (1.0 - smooth(0.035, 0.060, (a-BODY+0.02).abs()));       // clamp bands
    r += 0.030 * (1.0 - smooth(0.030, 0.055, (a-END+0.10).abs()));        // pipe lips
    r += 0.018 * (1.0 - smooth(0.030, 0.060, (a-1.18).abs()));            // beads in the shell
    r
}
fn cutbox(p: V, m: f32) -> f32 {
    // negative inside the quarter that is taken away
    let dx = (p[0]-(CUT0+CUT1)*0.5).abs() - (CUT1-CUT0)*0.5 + m;
    dx.max(-(p[1]-m*0.4)).max(-(p[2]-m*0.4))
}
fn map(p: V) -> (f32, u8) {
    let r = (p[1]*p[1]+p[2]*p[2]).sqrt();
    let out = (r - profile(p[0]))*0.72;
    let shell = out.max(-(r-(profile(p[0])-0.055))*0.72).max(p[0].abs()-END).max(-cutbox(p, 0.0));
    let mat = (r-0.945).max(p[0].abs()-SUB-0.02).max(-cutbox(p, 0.05));
    let core = (r-CORE).max(p[0].abs()-SUB).max(-cutbox(p, 0.10));
    let mut best = (shell, 1u8);
    if mat < best.0 { best = (mat, 2) }
    if core < best.0 + 0.0005 { best = (core, 3) }
    best
}
fn normal(p: V) -> V {
    let e = 0.0012; let f = |q: V| map(q).0;
    norm([f([p[0]+e,p[1],p[2]])-f([p[0]-e,p[1],p[2]]), f([p[0],p[1]+e,p[2]])-f([p[0],p[1]-e,p[2]]), f([p[0],p[1],p[2]+e])-f([p[0],p[1],p[2]-e])])
}
// a dark studio with soft boxes: what the steel mirrors
fn studio(d: V) -> V {
    let mut c = [0.012, 0.014, 0.018];
    let top = smooth(0.50, 0.80, d[1]) * smooth(-0.9, 0.2, d[2]+0.4);
    c = add(c, mul([0.85, 0.92, 1.0], 0.95*top));
    let strip = smooth(0.10, 0.17, d[1]) * (1.0 - smooth(0.27, 0.36, d[1])) * smooth(-0.2, 0.5, d[2]);
    c = add(c, mul([0.80, 0.88, 1.0], 0.34*strip));
    let low = smooth(-0.62, -0.50, d[1]) * (1.0 - smooth(-0.44, -0.30, d[1]));
    c = add(c, mul([0.35, 0.55, 0.95], 0.26*low));
    let back = smooth(0.45, 0.95, -d[2]);
    add(c, mul([0.30, 0.48, 0.85], 0.45*back))
}
fn occlusion(p: V, n: V) -> f32 {
    let mut o = 0.0; let mut k = 1.0;
    for i in 1..6 { let h = 0.035*i as f32; o += (h - map(add(p, mul(n, h))).0).max(0.0)*k; k *= 0.72 }
    (1.0 - 2.4*o).clamp(0.0, 1.0)
}
// the colour, how brightly this spot can glow and its place along the filter from 0 at the inlet to 1
fn shade(p: V, d: V, id: u8) -> (V, f32, f32) {
    let n = normal(p); let ao = occlusion(p, n);
    let refl = add(d, mul(n, -2.0*dot(d, n))); let fres = (1.0+dot(d, n)).clamp(0.0, 1.0).powi(4);
    let key = norm([-0.35, 0.80, 0.55]); let lam = dot(n, key).max(0.0);
    if id == 1 {
        let brushed = 0.97 + 0.03*((p[0]*210.0).sin()*(p[0]*77.0).sin());
        let edge = cutbox(p, 0.0).abs() < 0.012;                         // the sawn edge of the shell
        let base = if edge { [0.50, 0.54, 0.60] } else { [0.46, 0.49, 0.55] };
        let mut c = mul([base[0]*studio(refl)[0], base[1]*studio(refl)[1], base[2]*studio(refl)[2]], brushed);
        c = add(c, mul(base, 0.055*lam + 0.012)); c = add(c, mul([0.55, 0.70, 1.0], 0.22*fres));
        if edge { c = add(c, mul(base, 0.30*lam + 0.10)) }
        return (mul(c, 0.25+0.75*ao), 0.0, 0.0);
    }
    if id == 2 { return (mul([0.34, 0.35, 0.37], (0.16+0.55*lam)*ao), 0.0, 0.0) }
    // the core: walls and channels, sawn along or across
    let across = n[0].abs() > 0.7;
    let (u, v, iu, iv);
    if across {
        let a = p[1]/PITCH+100.5; let b = p[2]/PITCH+100.5;
        u = a.fract(); v = b.fract(); iu = a.floor() as i32; iv = b.floor() as i32;
    } else {
        let c = if n[1].abs() > 0.7 { p[2] } else { p[1] }; let a = c/PITCH+100.5;
        u = a.fract(); v = 0.5; iu = a.floor() as i32; iv = 0;
    }
    let round = n[1].abs().max(n[2].abs()) < 0.7 && !across || (p[1]*p[1]+p[2]*p[2]).sqrt() > CORE-0.004;
    let wall_col = [0.36, 0.38, 0.42];
    if round { return (mul(wall_col, (0.10+0.45*lam)*ao), 0.0, 0.0) }
    let w = 0.13; let hu = ((u-0.5).abs()-(0.5-w)).max(0.0)/w; let hv = if across { ((v-0.5).abs()-(0.5-w)).max(0.0)/w } else { 0.0 };
    let wall = hu.max(hv) > 0.0;
    let inlet = (iu+iv).rem_euclid(2) == 0;
    let lit = if across { 0.55 } else { 0.30+0.70*lam };
    if wall { return (mul(wall_col, (0.10+0.62*lit)*(0.45+0.55*ao)), 0.0, 0.0) }
    // plugs close the inlet channels at the outlet and the others at the inlet
    if !across {
        let end = if inlet { SUB-p[0] } else { p[0]+SUB };
        if end < 0.17 { return (mul([0.42, 0.43, 0.45], (0.10+0.55*lit)*ao), 0.0, 0.0) }
    }
    let bowl = 1.0 - (2.0*(u-0.5)/(1.0-2.0*w)).powi(2);                    // round floor of a channel sawn along
    let mut c = mul([0.17, 0.18, 0.20], (0.10+0.42*lit)*(1.0-0.62*bowl)*ao);
    if across { c = mul([0.05, 0.055, 0.065], 0.6) }
    if !inlet { return (c, 0.0, 0.0) }
    let shape = if across { 0.75 } else { 0.35+0.65*bowl };
    let grain = 0.86+0.14*((p[0]*61.0+iu as f32*2.1).sin()*(p[0]*37.0).cos());
    (c, shape*grain, ((p[0]+SUB)/(2.0*SUB)).clamp(0.004, 1.0))
}
fn main() {
    let a: Vec<String> = env::args().collect(); let f = |i: usize| a[i].parse::<f32>().unwrap();
    let (w, h, fine) = (f(1) as usize, f(2) as usize, f(3) as usize);
    let (az, el, zoom, cx) = (f(4).to_radians(), f(5).to_radians(), f(6), f(7));
    let eye = mul([-az.sin()*el.cos(), el.sin(), az.cos()*el.cos()], 14.0); let to = norm(mul(eye, -1.0));
    let right = norm(cross(to, [0.0, 1.0, 0.0])); let up = cross(right, to); let n = 12;
    let ray = |x: f32, y: f32| -> Option<(V, f32, f32)> {
        let sx = (x-w as f32*0.5)/h as f32*zoom+cx; let sy = -(y-h as f32*0.5)/h as f32*zoom;
        let d = norm(add(mul(to, 14.0), add(mul(right, sx), mul(up, sy)))); let mut t = 9.0;
        for _ in 0..260 {
            let p = add(eye, mul(d, t)); let m = map(p);
            if m.0 < 0.0011 { return Some(shade(p, d, m.1)) }
            t += m.0*0.85; if t > 20.0 { break }
        }
        None
    };
    // per pixel: red, green, blue, cover, glow, place
    let rows: Vec<Vec<(usize, Vec<[f32; 6]>)>> = thread::scope(|s| {
        let parts: Vec<_> = (0..n).map(|k| { let ray = &ray; s.spawn(move || (k..h).step_by(n).map(|y| (y, (0..w).map(|x| {
            let mut sum = [0f32; 6];
            for i in 0..fine*fine {
                let at = |v: usize| (v as f32+0.5)/fine as f32;
                if let Some((c, glow, place)) = ray(x as f32+at(i%fine), y as f32+at(i/fine)) {
                    for k in 0..3 { sum[k] += c[k] } sum[3] += 1.0; sum[4] += glow; sum[5] += glow*place;
                }
            }
            sum
        }).collect())).collect::<Vec<_>>()) }).collect();
        parts.into_iter().map(|p| p.join().unwrap()).collect()
    });
    let enc = |v: f32| ((v.max(0.0)/(1.0+0.18*v)).powf(1.0/2.2).min(1.0)*255.0) as u8;
    let mut out = vec![0u8; w*h*6]; let all = (fine*fine) as f32;
    for (y, row) in rows.into_iter().flatten() { for (x, v) in row.iter().enumerate() {
        let o = &mut out[(y*w+x)*6..(y*w+x)*6+6];
        for k in 0..3 { o[k] = enc(if v[3] > 0.0 { v[k]/v[3] } else { 0.0 }) }
        o[3] = (v[3]/all*255.0) as u8; o[4] = enc(v[4]/all); o[5] = if v[4] > 0.0 { (v[5]/v[4]*255.0) as u8 } else { 0 };
    } }
    fs::write(&a[8], out).unwrap();
}
