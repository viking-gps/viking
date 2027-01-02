// Copyright: CC0
//
// Test program to check that exported GPX files are valid XML,
//  i.e. that every namespace prefix in the file has been declared

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <expat.h>
#include "viktrwlayer.h"
#include "viklayer_defaults.h"
#include "settings.h"
#include "preferences.h"
#include "download.h"
#include "globals.h"
#include "gpx.h"

#define XMLNS_GPXX " xmlns:gpxx=\"http://www.garmin.com/xmlschemas/GpxExtensions/v3\""
#define XMLNS_OSMAND " xmlns:osmand=\"https://osmand.net\""
#define XMLNS_XSI " xmlns:xsi=\"http://www.w3.org/2001/XMLSchema-instance\""
#define GPXX_BLUE "<gpxx:TrackExtension><gpxx:DisplayColor>Blue</gpxx:DisplayColor></gpxx:TrackExtension>"
#define GPXX_RED "<gpxx:TrackExtension><gpxx:DisplayColor>Red</gpxx:DisplayColor></gpxx:TrackExtension>"
#define OSMAND_GREEN "<osmand:color>#00ff00</osmand:color>"
#define OSMAND_INLINE "<osmand:color xmlns:osmand=\"https://osmand.net\">#00ff00</osmand:color>"
#define XSI_ATTRIBUTE "<color xsi:type=\"text\">green</color>"

// Add the contents of a GPX 1.x file with one track to the layer
static void read_gpx ( VikTrwLayer *vtl, gint minor, const gchar *namespaces, const gchar *name, const gchar *extensions, gboolean append )
{
  FILE *ff = tmpfile ();
  fprintf ( ff, "<?xml version=\"1.0\"?>\n"
            "<gpx version=\"1.%d\" creator=\"test\" xmlns=\"http://www.topografix.com/GPX/1/%d\"%s>\n"
            "<trk><name>%s</name>%s%s%s<trkseg>\n"
            "<trkpt lat=\"0.0\" lon=\"0.0\"></trkpt>\n"
            "<trkpt lat=\"0.1\" lon=\"0.1\"></trkpt>\n"
            "</trkseg></trk>\n</gpx>\n",
            minor, minor, namespaces, name, *extensions ? "<extensions>" : "", extensions, *extensions ? "</extensions>" : "" );
  rewind ( ff );
  (void)a_gpx_read_file ( vtl, ff, NULL, append );
  fclose ( ff );
}

// Export the track, or the whole layer if it is NULL
static gboolean check_export ( const gchar *test, VikTrwLayer *vtl, VikTrack *trk, const gchar *expected )
{
  GpxWritingOptions options = { FALSE, FALSE, TRUE, FALSE, vik_trw_layer_get_gpx_version ( vtl ) };
  FILE *ff = tmpfile ();
  if ( trk )
    a_gpx_write_track_file ( vtl, trk, ff, &options );
  else
    a_gpx_write_file ( vtl, ff, &options, NULL );
  long length = ftell ( ff );
  rewind ( ff );
  gchar *text = g_malloc0 ( length + 1 );
  size_t count = fread ( text, 1, length, ff );
  fclose ( ff );

  XML_Parser parser = XML_ParserCreateNS ( NULL, ' ' );
  gboolean ok = TRUE;
  if ( XML_Parse ( parser, text, count, TRUE ) != XML_STATUS_OK ) {
    fprintf ( stderr, "%s, %s: %s\n", test, trk ? "track" : "layer", XML_ErrorString(XML_GetErrorCode(parser)) );
    ok = FALSE;
  }
  else if ( expected && !strstr(text, expected) ) {
    fprintf ( stderr, "%s, %s: '%s' is missing\n", test, trk ? "track" : "layer", expected );
    ok = FALSE;
  }
  XML_ParserFree ( parser );
  g_free ( text );
  return ok;
}

static gboolean check ( const gchar *test, gint minor, const gchar *namespaces, const gchar *extensions, gboolean append, const gchar *expected )
{
  VikTrwLayer *vtl = VIK_TRW_LAYER(vik_layer_create ( VIK_LAYER_TRW, NULL, FALSE ));
  read_gpx ( vtl, minor, namespaces, "First", extensions, FALSE );
  if ( append )
    // The layer then has the header of this file
    read_gpx ( vtl, minor, "", "Second", "", TRUE );

  VikTrack *trk = vik_trw_layer_get_track ( vtl, "First" );
  trk->has_color = TRUE;
  (void)gdk_color_parse ( "#ff0000", &trk->color );

  gboolean ok = check_export ( test, vtl, trk, expected );
  ok &= check_export ( test, vtl, NULL, expected );
  g_object_unref ( vtl );
  return ok;
}

int main ( int argc, char *argv[] )
{
  // Some stuff must be initialized as it gets auto used
  a_settings_init ();
  a_preferences_init ();
  a_vik_preferences_init ();
  a_layer_defaults_init ();
  a_download_init ();

  gboolean ok = TRUE;
  // The track color can only be written when 'gpxx' has been declared
  ok &= check ( "No extensions", 1, "", "", FALSE, NULL );
  ok &= check ( "Only gpxx declared", 1, XMLNS_GPXX, "", FALSE, GPXX_RED );
  ok &= check ( "gpxx color", 1, XMLNS_GPXX, GPXX_BLUE, FALSE, GPXX_RED );
  // Extensions of other kinds are kept, unless the prefix got lost
  ok &= check ( "osmand color", 1, XMLNS_OSMAND, OSMAND_GREEN, FALSE, OSMAND_GREEN );
  ok &= check ( "gpxx color, file appended", 1, XMLNS_GPXX, GPXX_BLUE, TRUE, NULL );
  ok &= check ( "osmand color, file appended", 1, XMLNS_OSMAND, OSMAND_GREEN, TRUE, NULL );
  ok &= check ( "osmand color with own declaration, file appended", 1, "", OSMAND_INLINE, TRUE, OSMAND_INLINE );
  ok &= check ( "xsi attribute", 1, XMLNS_XSI, XSI_ATTRIBUTE, FALSE, XSI_ATTRIBUTE );
  ok &= check ( "xsi attribute, file appended", 1, XMLNS_XSI, XSI_ATTRIBUTE, TRUE, NULL );
  // GPX 1.0 has no extensions, and Viking writes its own header then
  ok &= check ( "osmand color in GPX 1.0", 0, XMLNS_OSMAND, OSMAND_GREEN, FALSE, NULL );

  a_download_uninit ();
  a_layer_defaults_uninit ();
  a_preferences_uninit ();
  a_settings_uninit ();

  return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
