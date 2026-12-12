#define PACKAGE "gst-zstddec"

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <gst/gst.h>
#include <zstd.h>

/* type macros, instance and class structures. */
#define GST_TYPE_ZSTD_DEC (gst_zstd_dec_get_type ())
#define GST_ZSTD_DEC(obj) (G_TYPE_CHECK_INSTANCE_CAST ((obj), GST_TYPE_ZSTD_DEC, GstZstdDec))

/* Element instance: input and output pads plus the zstd decoder context. */
typedef struct _GstZstdDec
{
  GstElement element;
  GstPad *sinkpad;
  GstPad *srcpad;
  ZSTD_DStream *dctx;
} GstZstdDec;

typedef struct _GstZstdDecClass
{
  GstElementClass parent_class;
} GstZstdDecClass;

GType gst_zstd_dec_get_type (void);

/* Both pads accept any caps: the input is a raw zstd byte stream. */
static GstStaticPadTemplate sink_template = GST_STATIC_PAD_TEMPLATE ("sink",
    GST_PAD_SINK, GST_PAD_ALWAYS, GST_STATIC_CAPS_ANY);

static GstStaticPadTemplate src_template = GST_STATIC_PAD_TEMPLATE ("src",
    GST_PAD_SRC, GST_PAD_ALWAYS, GST_STATIC_CAPS_ANY);

/* Receives compressed data. A buffer can end in the middle of a zstd frame,
 * so the decoder context persists between calls. Output is pushed in chunks
 * until the whole input buffer has been consumed. */
static GstFlowReturn
gst_zstd_dec_chain (GstPad * pad, GstObject * parent, GstBuffer * buf)
{
  GstZstdDec *self = GST_ZSTD_DEC (parent);
  GstMapInfo map;
  GstFlowReturn ret = GST_FLOW_OK;
  ZSTD_inBuffer in;

  (void) pad;

  if (!gst_buffer_map (buf, &map, GST_MAP_READ)) {
    gst_buffer_unref (buf);
    return GST_FLOW_ERROR;
  }

  in.src = map.data;
  in.size = map.size;
  in.pos = 0;

  while (in.pos < in.size && ret == GST_FLOW_OK) {
    GstBuffer *out_buf;
    GstMapInfo out_map;
    ZSTD_outBuffer out;
    size_t res;

    out_buf = gst_buffer_new_allocate (NULL, ZSTD_DStreamOutSize (), NULL);
    gst_buffer_map (out_buf, &out_map, GST_MAP_WRITE);
    out.dst = out_map.data;
    out.size = out_map.size;
    out.pos = 0;

    res = ZSTD_decompressStream (self->dctx, &out, &in);
    gst_buffer_unmap (out_buf, &out_map);

    if (ZSTD_isError (res)) {
      GST_ELEMENT_ERROR (GST_ELEMENT (self), STREAM, DECODE,
          ("Zstandard decode error"), ("%s", ZSTD_getErrorName (res)));
      gst_buffer_unref (out_buf);
      ret = GST_FLOW_ERROR;
      break;
    }

    if (out.pos > 0) {
      gst_buffer_set_size (out_buf, out.pos);
      ret = gst_pad_push (self->srcpad, out_buf);
    } else {
      gst_buffer_unref (out_buf);
    }
  }

  gst_buffer_unmap (buf, &map);
  gst_buffer_unref (buf);
  return ret;
}

/* Frees the decoder context when the element is destroyed. */
static void
gst_zstd_dec_finalize (GObject * object)
{
  GstZstdDec *self = GST_ZSTD_DEC (object);

  ZSTD_freeDStream (self->dctx);
  G_OBJECT_CLASS (g_type_class_peek_parent (G_OBJECT_GET_CLASS (object)))->finalize (object);
}

/* Creates the decoder context and the two pads. */
static void
gst_zstd_dec_init (GstZstdDec * self)
{
  self->dctx = ZSTD_createDStream ();

  self->sinkpad = gst_pad_new_from_static_template (&sink_template, "sink");
  gst_pad_set_chain_function (self->sinkpad, gst_zstd_dec_chain);
  gst_element_add_pad (GST_ELEMENT (self), self->sinkpad);

  self->srcpad = gst_pad_new_from_static_template (&src_template, "src");
  gst_element_add_pad (GST_ELEMENT (self), self->srcpad);
}

/* Sets element metadata, pad templates and the finalize handler. */
static void
gst_zstd_dec_class_init (GstZstdDecClass * klass)
{
  GObjectClass *gobject_class = G_OBJECT_CLASS (klass);
  GstElementClass *element_class = GST_ELEMENT_CLASS (klass);

  gobject_class->finalize = gst_zstd_dec_finalize;

  gst_element_class_set_static_metadata (element_class,
      "Zstandard decoder", "Codec/Decoder",
      "Decompresses Zstandard streams", "gst-zstddec");

  gst_element_class_add_static_pad_template (element_class, &sink_template);
  gst_element_class_add_static_pad_template (element_class, &src_template);
}

G_DEFINE_TYPE (GstZstdDec, gst_zstd_dec, GST_TYPE_ELEMENT)

/* Registers the zstddec element with the plugin. */
static gboolean
plugin_init (GstPlugin * plugin)
{
  return gst_element_register (plugin, "zstddec", GST_RANK_NONE,
      GST_TYPE_ZSTD_DEC);
}

GST_PLUGIN_DEFINE (GST_VERSION_MAJOR, GST_VERSION_MINOR,
    zstddec,
    "Zstandard decoder plugin",
    plugin_init, "0.1.0", "LGPL", "gst-zstddec",
    "https://example.com")