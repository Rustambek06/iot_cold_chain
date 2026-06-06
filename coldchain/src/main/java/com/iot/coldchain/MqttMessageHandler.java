package com.iot.coldchain;

import org.springframework.context.annotation.Bean;
import org.springframework.integration.annotation.ServiceActivator;
import org.springframework.messaging.MessageHandler;
import org.springframework.stereotype.Component;

import java.time.LocalDateTime;
import java.time.format.DateTimeFormatter;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

@Component
public class MqttMessageHandler {

    private static final DateTimeFormatter dtf = DateTimeFormatter.ofPattern("yyyy-MM-dd HH:mm:ss");

    @Bean
    @ServiceActivator(inputChannel = "mqttInputChannel")
    public MessageHandler handler() {
        return message -> {
            String payload = (String) message.getPayload();

            try {
                // Parsing basic JSON values using Regex to avoid heavy Jackson dependencies
                String containerId = fetchValue(payload, "\"container_id\":\"(.*?)\"");
                String temperature = fetchValue(payload, "\"temperature\":([^,}]+)");
                String humidity = fetchValue(payload, "\"humidity\":([^,}]+)");

                // Formatting a professional ERP-style console log
                System.out.println("\n================ [ ERP INBOUND TELEMETRY ] ================");
                System.out.println("⏳ Timestamp    : " + dtf.format(LocalDateTime.now()));
                System.out.println("📦 Container ID : " + containerId);
                System.out.println("🌡️ Temperature  : " + temperature + " °C");
                System.out.println("💧 Humidity     : " + humidity + " %");

                // Simple backend scoring logic based on the 8.0°C threshold from requirements
                double tempVal = Double.parseDouble(temperature);
                if (tempVal > 8.0) {
                    System.out.println("🚨 SHIPMENT STATUS: [CRITICAL OVERHEATING] -> Forwarded to Claims Dept!");
                } else {
                    System.out.println("✅ SHIPMENT STATUS: [OK] -> Safe transit conditions maintained.");
                }
                System.out.println("===========================================================");

            } catch (Exception e) {
                System.out.println("⚠️ Error processing ERP business logic payload: " + payload);
            }
        };
    }

    private String fetchValue(String rawJson, String regex) {
        Pattern pattern = Pattern.compile(regex);
        Matcher matcher = pattern.matcher(rawJson);
        if (matcher.find()) {
            return matcher.group(1).trim();
        }
        return "N/A";
    }
}