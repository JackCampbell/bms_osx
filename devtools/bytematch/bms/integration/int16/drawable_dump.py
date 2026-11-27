"""lldb command `drawable_dump <name>`: what the game's window really presents.

Run while stopped in SDL_GL_SwapWindow(window) on the thread that owns the GL context. Prints the
window and drawable sizes, the GL viewport and scissor, and writes the window framebuffer's back
buffer (what the swap is about to show, not the game's backbuffer that `jpeg` reads) to
$INT16_OUT/<name>.png. GL bindings are restored. Prints, per quadrant and for the right and top
bands that a point-sized viewport would leave undrawn, the share of pure black pixels and the
number of distinct colours.
"""
import os
import struct
import zlib

import lldb

GL_VIEWPORT, GL_SCISSOR_BOX, GL_SCISSOR_TEST = 0x0BA2, 0x0C10, 0x0C11
GL_READ_FRAMEBUFFER, GL_READ_FRAMEBUFFER_BINDING, GL_DRAW_FRAMEBUFFER_BINDING = 0x8CA8, 0x8CAA, 0x8CA6
GL_PIXEL_PACK_BUFFER_BINDING, GL_BGRA, GL_UNSIGNED_BYTE = 0x88ED, 0x80E1, 0x1401


def evaluate(frame, text):
    options = lldb.SBExpressionOptions()
    options.SetTimeoutInMicroSeconds(60 * 1000 * 1000)
    value = frame.EvaluateExpression(text, options)
    # a void expression reports an "error" with this code
    error = value.GetError()
    if error.Fail() and error.GetError() != 0x1001:
        raise RuntimeError('%s: %s' % (text, error.GetCString()))
    return value


def write_png(path, width, height, rows):
    def chunk(kind, data):
        return struct.pack('>I', len(data)) + kind + data + struct.pack('>I', zlib.crc32(kind + data))
    body = b''.join(b'\0' + row for row in rows)
    with open(path, 'wb') as stream:
        stream.write(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', width, height, 8, 2, 0, 0, 0))
                     + chunk(b'IDAT', zlib.compress(body, 6)) + chunk(b'IEND', b''))


def drawable_dump(debugger, command, result, internal_dict):
    name = command.strip() or 'drawable'
    process = debugger.GetSelectedTarget().GetProcess()
    frame = process.GetSelectedThread().GetFrameAtIndex(0)
    window = frame.FindRegister('x0').GetValueAsUnsigned()
    scratch = evaluate(frame, '(int *)calloc(64, sizeof(int))').GetValueAsUnsigned()

    def ints(count):
        error = lldb.SBError()
        data = process.ReadMemory(scratch, 4 * count, error)
        return list(struct.unpack('<%di' % count, data))

    def get(enum, count=1):
        evaluate(frame, '((void(*)(unsigned int, int *))glGetIntegerv)(%d, (int *)%d)' % (enum, scratch))
        return ints(count)

    evaluate(frame, '((void(*)(void *, int *, int *))SDL_GL_GetDrawableSize)((void *)%d, (int *)%d, (int *)%d)'
             % (window, scratch, scratch + 4))
    width, height = ints(2)
    evaluate(frame, '((void(*)(void *, int *, int *))SDL_GetWindowSize)((void *)%d, (int *)%d, (int *)%d)'
             % (window, scratch, scratch + 4))
    window_size = ints(2)
    state = dict(viewport=get(GL_VIEWPORT, 4), scissor_box=get(GL_SCISSOR_BOX, 4), scissor_test=get(GL_SCISSOR_TEST)[0],
                 read_fbo=get(GL_READ_FRAMEBUFFER_BINDING)[0], draw_fbo=get(GL_DRAW_FRAMEBUFFER_BINDING)[0],
                 pack_buffer=get(GL_PIXEL_PACK_BUFFER_BINDING)[0])
    print('DRAWABLE %s: window %dx%d points, drawable %dx%d, %s' % (
        name, window_size[0], window_size[1], width, height,
        ', '.join('%s %s' % item for item in sorted(state.items()))))
    if state['pack_buffer']:
        raise RuntimeError('a pixel pack buffer is bound')
    size = width * height * 4
    pixels = evaluate(frame, '(void *)calloc(1, %d)' % size).GetValueAsUnsigned()
    bind = '((void(*)(unsigned int, unsigned int))glBindFramebufferEXT)(%d, %d)'
    evaluate(frame, bind % (GL_READ_FRAMEBUFFER, 0))
    evaluate(frame, '((void(*)(int, int, int, int, unsigned int, unsigned int, void *))glReadPixels)'
                    '(0, 0, %d, %d, %d, %d, (void *)%d)' % (width, height, GL_BGRA, GL_UNSIGNED_BYTE, pixels))
    evaluate(frame, bind % (GL_READ_FRAMEBUFFER, state['read_fbo']))
    gl_error = evaluate(frame, '((unsigned int(*)(void))glGetError)()').GetValueAsUnsigned()
    error = lldb.SBError()
    data = process.ReadMemory(pixels, size, error)
    evaluate(frame, '(void)free((void *)%d)' % pixels)
    evaluate(frame, '(void)free((void *)%d)' % scratch)
    if error.Fail():
        raise RuntimeError(error.GetCString())
    rows = []
    for y in range(height - 1, -1, -1):  # GL's origin is the bottom left
        line = data[y * width * 4:(y + 1) * width * 4]
        rgb = bytearray(width * 3)
        rgb[0::3], rgb[1::3], rgb[2::3] = line[2::4], line[1::4], line[0::4]
        rows.append(bytes(rgb))

    def region(x0, y0, x1, y1, step=4):  # top-left origin
        black = total = 0
        colours = set()
        for y in range(y0, y1, step):
            row = rows[y]
            for x in range(x0, x1, step):
                pixel = row[3 * x:3 * x + 3]
                total += 1
                black += pixel == b'\0\0\0'
                colours.add(pixel)
        return 'black %.4f, %d colours' % (black / float(total), len(colours))

    half_w, half_h = width // 2, height // 2
    for label, box in (('top-left', (0, 0, half_w, half_h)), ('top-right', (half_w, 0, width, half_h)),
                       ('bottom-left', (0, half_h, half_w, height)), ('bottom-right', (half_w, half_h, width, height)),
                       ('right band', (width - 64, 0, width, height)), ('top band', (0, 0, width, 64))):
        print('DRAWABLE %s %s: %s' % (name, label, region(*box)))
    out = os.path.join(os.environ.get('INT16_OUT', '.'), name + '.png')
    write_png(out, width, height, rows)
    print('DRAWABLE %s: glGetError 0x%x, wrote %s' % (name, gl_error, out))


def __lldb_init_module(debugger, internal_dict):
    debugger.HandleCommand('command script add -f %s.drawable_dump drawable_dump' % __name__)
