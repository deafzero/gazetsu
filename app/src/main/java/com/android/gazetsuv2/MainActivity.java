package com.android.gazetsuv2;

//import static java.lang.Integer.sum;

import android.app.Activity;
import android.graphics.Color;
import android.os.Bundle;
import com.android.gazetsuv2.screen.Box;
import com.android.gazetsuv2.screen.Modifier;
public class MainActivity extends Activity {

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);



        // Box
        Box mybox = new Box(this);
        mybox.setContentAlignment(Box.Alignment.TOP_START);
        Modifier.of(mybox)
                .fillMaxSize()
                .background(Color.WHITE)
                .paddingVerticalDp(10);
        // add to screen
        setContentView(mybox);

        GazetsuLogic.Start(this);




    }

}