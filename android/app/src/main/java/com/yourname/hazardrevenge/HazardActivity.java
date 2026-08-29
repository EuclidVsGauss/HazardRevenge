package com.yourname.hazardrevenge;

import org.libsdl.app.SDLActivity;

/** The game's activity: SDL is linked statically into libmain.so, so that is the only library to load. */
public class HazardActivity extends SDLActivity {
    @Override
    protected String[] getLibraries() {
        return new String[] { "main" };
    }
}
