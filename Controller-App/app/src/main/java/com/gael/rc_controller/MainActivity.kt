package com.gael.rc_controller

import android.Manifest
import android.content.ContentValues.TAG
import android.content.pm.PackageManager
import android.os.Bundle
import android.util.Log
import android.util.Log.e
import androidx.activity.ComponentActivity
import androidx.activity.compose.rememberLauncherForActivityResult
import androidx.activity.compose.setContent
import androidx.activity.enableEdgeToEdge
import androidx.activity.result.contract.ActivityResultContracts
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.padding
import androidx.compose.material3.Button
import androidx.compose.material3.Scaffold
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.rememberCoroutineScope
import androidx.compose.ui.Modifier
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.tooling.preview.Preview
import androidx.core.content.ContextCompat
import androidx.core.content.ContextCompat.checkSelfPermission
import com.gael.rc_controller.ui.theme.RCControllerTheme
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.launch
import java.net.DatagramPacket
import java.net.DatagramSocket
import java.net.InetAddress


const val ESP_IP = "192.168.1.206"
const val PORT = 5000

class MainActivity : ComponentActivity() {
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        enableEdgeToEdge()
        setContent {
            RCControllerTheme {
                Scaffold(modifier = Modifier.fillMaxSize()) { innerPadding ->
                    Greeting(
                        name = "Android",
                        modifier = Modifier.padding(innerPadding)
                    )
                }
            }
        }
    }
}

@Composable
fun Greeting(name: String, modifier: Modifier = Modifier) {


    val scope = rememberCoroutineScope()
    val launcher = rememberLauncherForActivityResult(ActivityResultContracts.RequestPermission()) {granted -> Log.d(TAG, "$granted") }
    val context = LocalContext.current
    LaunchedEffect(Unit){ if(ContextCompat.checkSelfPermission(context, Manifest.permission.ACCESS_LOCAL_NETWORK) != PackageManager.PERMISSION_GRANTED)
    {launcher.launch(Manifest.permission.ACCESS_LOCAL_NETWORK)}
    }

    Button(
        onClick =  {
            scope.launch(Dispatchers.IO){Log.d(TAG, "Greeting: $name")
                try {
                    val inetaddr = InetAddress.getByName(ESP_IP)
                    val data = "0,0".toByteArray()
                    val packet = DatagramPacket(data, data.size, inetaddr, PORT)
                    DatagramSocket().use { socket -> socket.send(packet) }
                } catch(e: Exception){Log.e(TAG, "send Failed", e)}
            }},
        
        content = {Text(
            text = "Stop"
        )},
        modifier = modifier
    )

}


@Preview(showBackground = true)
@Composable
fun GreetingPreview() {
    RCControllerTheme {
        Greeting("Android")
    }
}