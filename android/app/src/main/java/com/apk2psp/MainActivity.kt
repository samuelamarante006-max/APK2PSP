package com.apk2psp

import android.app.Activity
import android.os.Bundle
import android.content.Intent
import android.net.Uri
import android.view.View
import android.widget.Button
import android.widget.EditText
import android.widget.TextView
import android.widget.ProgressBar
import android.widget.Toast
import java.io.File

class MainActivity : Activity() {

    private lateinit var gameName: EditText
    private lateinit var fileInfo: TextView
    private lateinit var progress: ProgressBar

    private var apkUri: Uri? = null
    private var dataUri: Uri? = null

    companion object {
        init {
            System.loadLibrary("apk2psp")
        }
    }

    private external fun analyzeAPK(filePath: String): String

    private external fun extractAPK(
        filePath: String,
        outputPath: String
    ): String

    private external fun createEmptyPBP(outputPath: String): Boolean

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        setContentView(R.layout.activity_main)

        gameName = findViewById(R.id.gameName)
        fileInfo = findViewById(R.id.fileInfo)
        progress = findViewById(R.id.progress)

        findViewById<Button>(R.id.importApk).setOnClickListener {
            selectFile(1)
        }

        findViewById<Button>(R.id.importData).setOnClickListener {
            selectFile(2)
        }

        findViewById<Button>(R.id.analyze).setOnClickListener {
            val uri = apkUri

            if (uri == null) {
                Toast.makeText(
                    this,
                    "Importe um APK primeiro!",
                    Toast.LENGTH_SHORT
                ).show()
                return@setOnClickListener
            }

            analyzeAndExtract(uri)
        }

        findViewById<Button>(R.id.export).setOnClickListener {
            Toast.makeText(
                this,
                "A exportação do jogo PSP ainda está em desenvolvimento.",
                Toast.LENGTH_LONG
            ).show()
        }
    }

    private fun analyzeAndExtract(uri: Uri) {

        progress.visibility = View.VISIBLE
        fileInfo.text = "Preparando análise do APK..."

        Thread {

            try {
                val apkFile = File(cacheDir, "jogo_importado.apk")

                contentResolver.openInputStream(uri)?.use { input ->
                    apkFile.outputStream().use { output ->
                        input.copyTo(output)
                    }
                } ?: throw Exception("Não foi possível abrir o APK.")

                val analysis = analyzeAPK(apkFile.absolutePath)

                val outputDirectory = File(
                    getExternalFilesDir(null),
                    "APK2PSP/RecursosExtraidos"
                )

                if (!outputDirectory.exists() &&
                    !outputDirectory.mkdirs()) {
                    throw Exception("Não foi possível criar a pasta de saída.")
                }

                val extraction = extractAPK(
                    apkFile.absolutePath,
                    outputDirectory.absolutePath
                )

                runOnUiThread {
                    fileInfo.text =
                        "$analysis\n\n$extraction\n\n" +
                        "Recursos disponíveis em:\n" +
                        outputDirectory.absolutePath

                    progress.visibility = View.GONE

                    Toast.makeText(
                        this,
                        "Análise e extração finalizadas!",
                        Toast.LENGTH_LONG
                    ).show()
                }

            } catch (e: Exception) {

                runOnUiThread {
                    fileInfo.text = "ERRO:\n${e.message}"
                    progress.visibility = View.GONE

                    Toast.makeText(
                        this,
                        "Falha ao analisar o APK.",
                        Toast.LENGTH_LONG
                    ).show()
                }
            }
        }.start()
    }

    private fun selectFile(type: Int) {

        val intent = Intent(Intent.ACTION_OPEN_DOCUMENT)

        intent.type = if (type == 1) {
            "application/vnd.android.package-archive"
        } else {
            "*/*"
        }

        intent.addCategory(Intent.CATEGORY_OPENABLE)

        startActivityForResult(intent, type)
    }

    @Deprecated("Deprecated in Android API")
    override fun onActivityResult(
        requestCode: Int,
        resultCode: Int,
        data: Intent?
    ) {
        super.onActivityResult(requestCode, resultCode, data)

        if (resultCode != RESULT_OK || data?.data == null) {
            return
        }

        val uri = data.data!!

        when (requestCode) {

            1 -> {
                apkUri = uri
                fileInfo.text = "APK selecionado:\n$uri"
            }

            2 -> {
                dataUri = uri

                Toast.makeText(
                    this,
                    "Dados selecionados!",
                    Toast.LENGTH_SHORT
                ).show()
            }
        }
    }
}
