"""Tiny isometric voxel renderer for the port's artwork (all original).
World: x runs to the lower right, y (forward) to the upper right, z up. One tile = 48 px wide (dx 24, dy 12 per axis step),
one unit of height = 24 px. Boxes show their top, their +x face and their -y face (the three the camera sees).
Sprites are drawn 4x oversampled, reduced with premultiplied alpha, cropped, and returned with the anchor = where world (0,0,0) lands."""
import numpy as np
from PIL import Image, ImageDraw

SS = 4
class Canvas:
    def __init__(self, scale=1.0, size=(520, 520), origin=(260, 300)):
        self.k = scale
        self.im = Image.new('RGBA', (size[0] * SS, size[1] * SS), (0, 0, 0, 0))
        self.d = ImageDraw.Draw(self.im)
        self.ox, self.oy = origin[0] * SS, origin[1] * SS

    def p(self, x, y, z):
        return (self.ox + 24 * self.k * (x + y) * SS, self.oy + (12 * self.k * (x - y) - 24 * self.k * z) * SS)

    def poly(self, pts, col):
        self.d.polygon([self.p(*q) for q in pts], fill=tuple(int(c) for c in col) + (255,))

    def box(self, x0, y0, z0, x1, y1, z1, col, tops=None):
        c = np.array(col, float)
        top = tops if tops is not None else np.minimum(255, c * 1.0)
        left = c * 0.80      # the -y face
        right = c * 0.62     # the +x face
        self.poly([(x1, y0, z0), (x1, y1, z0), (x1, y1, z1), (x1, y0, z1)], right)
        self.poly([(x0, y0, z0), (x1, y0, z0), (x1, y0, z1), (x0, y0, z1)], left)
        self.poly([(x0, y0, z1), (x1, y0, z1), (x1, y1, z1), (x0, y1, z1)], top)

    def flat(self, x0, y0, x1, y1, z, col):
        self.poly([(x0, y0, z), (x1, y0, z), (x1, y1, z), (x0, y1, z)], col)

    def done(self):
        a = np.asarray(self.im).astype(np.float64)
        al = a[..., 3:4] / 255.0
        pm = np.concatenate([a[..., :3] * al, a[..., 3:4]], -1)
        h, w = pm.shape[0] // SS, pm.shape[1] // SS
        pm = pm[:h * SS, :w * SS].reshape(h, SS, w, SS, 4).mean((1, 3))
        alpha = pm[..., 3:4]
        rgb = np.where(alpha > 0.5, pm[..., :3] / np.maximum(alpha / 255.0, 1e-6), 0)
        out = np.concatenate([np.clip(rgb, 0, 255), alpha], -1).astype(np.uint8)
        out[..., 3] = np.where(out[..., 3] < 6, 0, out[..., 3])
        ys, xs = np.nonzero(out[..., 3])
        x0, x1, y0, y1 = xs.min(), xs.max() + 1, ys.min(), ys.max() + 1
        return Image.fromarray(out[y0:y1, x0:x1], 'RGBA'), (self.ox // SS - x0, self.oy // SS - y0)
