use std::ops::{Add, Mul, Sub};

#[derive(Clone, Copy, Debug)]
struct Vec3 {
    x: f64,
    y: f64,
    z: f64,
}

impl Sub for Vec3 {
    type Output = Vec3;
    fn sub(self, b: Vec3) -> Vec3 {
        Vec3 { x: self.x - b.x, y: self.y - b.y, z: self.z - b.z }
    }
}

impl Add for Vec3 {
    type Output = Vec3;
    fn add(self, b: Vec3) -> Vec3 {
        Vec3 { x: self.x + b.x, y: self.y + b.y, z: self.z + b.z }
    }
}

impl Mul<Vec3> for f64 {
    type Output = Vec3;
    fn mul(self, a: Vec3) -> Vec3 {
        Vec3 { x: self * a.x, y: self * a.y, z: self * a.z }
    }
}

fn punto(a: Vec3, b: Vec3) -> f64 {
    a.x * b.x + a.y * b.y + a.z * b.z
}

fn choca(origen: Vec3, dir: Vec3, centro: Vec3, radio: f64) -> Option<f64> {
    let oc = origen - centro;
    let b = punto(oc, dir);
    let d = b * b - (punto(oc, oc) - radio * radio);
    if d < 0.0 {
        return None;
    }
    let t = -b - d.sqrt();
    if t < 1e-9 { None } else { Some(t) }
}

fn main() {
    let ojo = Vec3 { x: 0.0, y: 1.0, z: 0.0 };
    let c = Vec3 { x: 0.0, y: 1.0, z: 5.0 };
    let p = ojo + 4.0 * Vec3 { x: 0.0, y: 0.0, z: 1.0 };
    println!("{:?} {:?}", choca(ojo, Vec3 { x: 0.0, y: 0.0, z: 1.0 }, c, 1.0), p);
}
