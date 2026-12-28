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

fn dot(a: Vec3, b: Vec3) -> f64 {
    a.x * b.x + a.y * b.y + a.z * b.z
}

fn hit(origin: Vec3, dir: Vec3, center: Vec3, radius: f64) -> Option<f64> {
    let oc = origin - center;
    let b = dot(oc, dir);
    let d = b * b - (dot(oc, oc) - radius * radius);
    if d < 0.0 {
        return None;
    }
    let t = -b - d.sqrt();
    if t < 1e-9 { None } else { Some(t) }
}

fn main() {
    let eye = Vec3 { x: 0.0, y: 1.0, z: 0.0 };
    let c = Vec3 { x: 0.0, y: 1.0, z: 5.0 };
    let p = eye + 4.0 * Vec3 { x: 0.0, y: 0.0, z: 1.0 };
    println!("{:?} {:?}", hit(eye, Vec3 { x: 0.0, y: 0.0, z: 1.0 }, c, 1.0), p);
}
